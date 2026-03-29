#!/usr/bin/env python3
"""
BitNet 1.58-bit GNN Training on Tox21 (Pure Numpy + RDKit)

Architecture: 2-layer Graph Neural Network
  Layer 1: Message Passing + Linear (atom_features -> hidden_dim) + ReLU
  Layer 2: Linear (hidden_dim -> 1) + Sigmoid
  Readout: Mean pooling over atoms

Training: SGD with ternary quantization-aware training (STE)
Export: Packed ternary weights as C header for bitnet.h

Usage: python3 train_tox21_numpy.py
"""

import csv
import os
import sys
import numpy as np

# Suppress RDKit warnings
from rdkit import RDLogger
RDLogger.DisableLog('rdApp.*')
from rdkit import Chem

# ============================================================================
# CONFIG
# ============================================================================
DATASET_PATH = os.path.join(os.path.dirname(__file__),
    '../../benchmarks/datasets/tox21/tox21.csv')
TARGET_ENDPOINT = 'NR-AhR'  # 12 endpoints available
HIDDEN_DIM = 16              # feature dimension for message passing
NUM_ATOM_TYPES = 32          # max atom type index
LEARNING_RATE = 0.01
EPOCHS = 50
BATCH_SIZE = 64
SEED = 42
TRAIN_SPLIT = 0.8
TERNARY_THRESHOLD = 0.3      # weights with |w| < threshold become 0
EXPORT_PATH = os.path.join(os.path.dirname(__file__),
    '../weights/tox21_ternary.h')

np.random.seed(SEED)

# ============================================================================
# DATASET LOADING
# ============================================================================
def load_tox21(path, endpoint):
    """Load Tox21 CSV, extract molecular graphs and labels."""
    molecules = []
    with open(path) as f:
        reader = csv.DictReader(f)
        for row in reader:
            label_str = row[endpoint]
            if label_str not in ('0', '1'):
                continue  # skip missing labels
            smiles = row['smiles']
            mol = Chem.MolFromSmiles(smiles)
            if mol is None:
                continue

            # Extract atom types (capped at NUM_ATOM_TYPES-1)
            atom_types = []
            for atom in mol.GetAtoms():
                atype = min(atom.GetAtomicNum(), NUM_ATOM_TYPES - 1)
                atom_types.append(atype)

            # Build adjacency list (undirected)
            n = len(atom_types)
            adj = np.zeros((n, n), dtype=np.float32)
            for bond in mol.GetBonds():
                i, j = bond.GetBeginAtomIdx(), bond.GetEndAtomIdx()
                adj[i, j] = 1.0
                adj[j, i] = 1.0
            # Add self-loops
            adj += np.eye(n, dtype=np.float32)
            # Normalize: D^{-1} A
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0
            adj_norm = adj / degree

            molecules.append({
                'atoms': np.array(atom_types, dtype=np.int32),
                'adj': adj_norm,
                'n': n,
                'label': int(label_str),
            })
    return molecules

# ============================================================================
# MODEL: 2-Layer GNN
# ============================================================================
class TernaryGNN:
    """
    Layer 1: h = ReLU(A_norm @ one_hot(atoms) @ W1)  (message pass + transform)
    Layer 2: score = sigmoid(mean(h) @ W2 + b2)       (readout + classify)
    """
    def __init__(self, num_types, hidden_dim):
        scale1 = np.sqrt(2.0 / num_types)
        scale2 = np.sqrt(2.0 / hidden_dim)
        self.W1 = np.random.randn(num_types, hidden_dim).astype(np.float32) * scale1
        self.W2 = np.random.randn(hidden_dim, 1).astype(np.float32) * scale2
        self.b2 = np.zeros(1, dtype=np.float32)

    def quantize_ste(self, W):
        """Straight-Through Estimator: quantize forward, pass gradient through."""
        W_q = np.where(W > TERNARY_THRESHOLD, 1.0,
              np.where(W < -TERNARY_THRESHOLD, -1.0, 0.0))
        return W_q

    def forward(self, atoms, adj, use_ternary=False):
        """Forward pass. Returns (score, cache) for backprop."""
        n = len(atoms)

        # One-hot encoding of atom types
        X = np.zeros((n, NUM_ATOM_TYPES), dtype=np.float32)
        for i, a in enumerate(atoms):
            X[i, a] = 1.0

        # Layer 1: message passing + linear + ReLU
        W1 = self.quantize_ste(self.W1) if use_ternary else self.W1
        H_pre = adj @ X @ W1          # (n, hidden_dim)
        H = np.maximum(H_pre, 0.0)    # ReLU

        # Readout: mean pooling
        h_graph = H.mean(axis=0, keepdims=True)  # (1, hidden_dim)

        # Layer 2: linear + sigmoid
        W2 = self.quantize_ste(self.W2) if use_ternary else self.W2
        logit = h_graph @ W2 + self.b2  # (1, 1)
        score = 1.0 / (1.0 + np.exp(-np.clip(logit, -15, 15)))  # sigmoid

        cache = {
            'X': X, 'adj': adj, 'W1': W1, 'H_pre': H_pre, 'H': H,
            'h_graph': h_graph, 'W2': W2, 'logit': logit, 'score': score,
            'n': n,
        }
        return score.item(), cache

    def backward(self, label, cache):
        """Backward pass. Returns gradients for W1, W2, b2."""
        score = cache['score']
        # BCE gradient: d_loss/d_logit = score - label
        d_logit = score - label  # (1, 1)

        # Layer 2 gradients
        d_W2 = cache['h_graph'].T @ d_logit   # (hidden_dim, 1)
        d_b2 = d_logit.sum()
        d_h_graph = d_logit @ cache['W2'].T    # (1, hidden_dim)

        # Mean pooling backward
        n = cache['n']
        d_H = np.ones((n, 1), dtype=np.float32) * d_h_graph / n  # (n, hidden_dim)

        # ReLU backward
        d_H_pre = d_H * (cache['H_pre'] > 0).astype(np.float32)

        # Layer 1 gradients: H_pre = adj @ X @ W1
        d_W1 = (cache['adj'] @ cache['X']).T @ d_H_pre  # (num_types, hidden_dim)

        return d_W1, d_W2, d_b2

    def update(self, d_W1, d_W2, d_b2, lr):
        """SGD update."""
        self.W1 -= lr * d_W1
        self.W2 -= lr * d_W2
        self.b2 -= lr * d_b2

# ============================================================================
# TRAINING
# ============================================================================
def train(model, train_data, val_data, epochs, lr, use_ternary_epoch=30):
    """Train with optional ternary quantization in later epochs (QAT)."""
    for epoch in range(epochs):
        np.random.shuffle(train_data)
        use_ternary = (epoch >= use_ternary_epoch)

        # Training
        train_loss, train_correct = 0.0, 0
        for mol in train_data:
            score, cache = model.forward(mol['atoms'], mol['adj'], use_ternary)
            label = mol['label']

            # BCE loss
            eps = 1e-7
            loss = -(label * np.log(score + eps) + (1 - label) * np.log(1 - score + eps))
            train_loss += loss

            pred = 1 if score > 0.5 else 0
            if pred == label:
                train_correct += 1

            d_W1, d_W2, d_b2 = model.backward(label, cache)
            model.update(d_W1, d_W2, d_b2, lr)

        # Validation
        val_correct, val_total = 0, 0
        val_scores, val_labels = [], []
        for mol in val_data:
            score, _ = model.forward(mol['atoms'], mol['adj'], use_ternary)
            pred = 1 if score > 0.5 else 0
            if pred == mol['label']:
                val_correct += 1
            val_total += 1
            val_scores.append(score)
            val_labels.append(mol['label'])

        train_acc = train_correct / len(train_data)
        val_acc = val_correct / val_total
        auc = compute_auc(val_labels, val_scores)

        marker = " [QAT]" if use_ternary else ""
        print(f"Epoch {epoch+1:3d}/{epochs} | "
              f"Loss: {train_loss/len(train_data):.4f} | "
              f"Train Acc: {train_acc:.3f} | "
              f"Val Acc: {val_acc:.3f} | "
              f"Val AUC: {auc:.3f}{marker}")

    return model

def compute_auc(labels, scores):
    """Simple AUC-ROC computation (numpy only)."""
    pairs = sorted(zip(scores, labels), reverse=True)
    tp, fp, auc = 0, 0, 0.0
    total_pos = sum(labels)
    total_neg = len(labels) - total_pos
    if total_pos == 0 or total_neg == 0:
        return 0.5
    prev_fpr = 0.0
    for _, label in pairs:
        if label == 1:
            tp += 1
        else:
            fp += 1
            # Trapezoidal rule
            fpr = fp / total_neg
            tpr = tp / total_pos
            auc += tpr * (fpr - prev_fpr)
            prev_fpr = fpr
    return auc

# ============================================================================
# EXPORT TO C HEADER
# ============================================================================
def quantize_weights(W, threshold):
    """Quantize float weights to {-1, 0, +1}."""
    return np.where(W > threshold, 1,
           np.where(W < -threshold, -1, 0)).astype(np.int8)

def pack16_ternary(weights_16):
    """Pack 16 ternary weights into uint32. Encoding: 00=-1, 01=0, 10=+1."""
    packed = 0
    for i, w in enumerate(weights_16):
        if w == -1:
            code = 0
        elif w == 0:
            code = 1
        else:
            code = 2
        packed |= (code << (i * 2))
    return packed

def export_c_header(model, path, threshold):
    """Export ternary-quantized weights as C header for bitnet.h."""
    W1_q = quantize_weights(model.W1, threshold)
    W2_q = quantize_weights(model.W2, threshold)

    # Stats
    w1_nonzero = np.count_nonzero(W1_q)
    w1_total = W1_q.size
    w2_nonzero = np.count_nonzero(W2_q)
    w2_total = W2_q.size
    print(f"\nW1 sparsity: {100*(1-w1_nonzero/w1_total):.1f}% zeros ({w1_nonzero}/{w1_total} nonzero)")
    print(f"W2 sparsity: {100*(1-w2_nonzero/w2_total):.1f}% zeros ({w2_nonzero}/{w2_total} nonzero)")

    os.makedirs(os.path.dirname(path), exist_ok=True)

    with open(path, 'w') as f:
        f.write("/**\n")
        f.write(f" * Auto-generated ternary weights for Tox21 {TARGET_ENDPOINT}\n")
        f.write(f" * Architecture: GNN 2-layer, hidden_dim={HIDDEN_DIM}\n")
        f.write(f" * Quantization threshold: {threshold}\n")
        f.write(f" * Encoding: bitnet_pack16 format (00=-1, 01=0, 10=+1)\n")
        f.write(" */\n")
        f.write("#ifndef TOX21_TERNARY_H\n")
        f.write("#define TOX21_TERNARY_H\n\n")
        f.write("#include <stdint.h>\n\n")

        f.write(f"#define TOX21_NUM_ATOM_TYPES {NUM_ATOM_TYPES}\n")
        f.write(f"#define TOX21_HIDDEN_DIM {HIDDEN_DIM}\n")
        f.write(f"#define TOX21_TARGET \"{TARGET_ENDPOINT}\"\n\n")

        # W1: (NUM_ATOM_TYPES, HIDDEN_DIM) -> packed as rows of HIDDEN_DIM
        # Each row has HIDDEN_DIM weights, packed 16 per uint32
        f.write(f"/* W1: {NUM_ATOM_TYPES} x {HIDDEN_DIM} = {W1_q.size} weights */\n")
        packed_per_row = (HIDDEN_DIM + 15) // 16
        f.write(f"static const uint32_t tox21_w1[{NUM_ATOM_TYPES}][{packed_per_row}] = {{\n")
        for row in range(NUM_ATOM_TYPES):
            vals = []
            for p in range(packed_per_row):
                start = p * 16
                end = min(start + 16, HIDDEN_DIM)
                chunk = np.zeros(16, dtype=np.int8)
                chunk[:end-start] = W1_q[row, start:end]
                vals.append(f"0x{pack16_ternary(chunk):08X}")
            f.write(f"    {{ {', '.join(vals)} }},\n")
        f.write("};\n\n")

        # W2: (HIDDEN_DIM, 1) -> single row
        f.write(f"/* W2: {HIDDEN_DIM} x 1 = {W2_q.size} weights */\n")
        packed_w2 = (HIDDEN_DIM + 15) // 16
        f.write(f"static const uint32_t tox21_w2[{packed_w2}] = {{ ")
        vals = []
        w2_flat = W2_q.flatten()
        for p in range(packed_w2):
            start = p * 16
            end = min(start + 16, HIDDEN_DIM)
            chunk = np.zeros(16, dtype=np.int8)
            chunk[:end-start] = w2_flat[start:end]
            vals.append(f"0x{pack16_ternary(chunk):08X}")
        f.write(', '.join(vals))
        f.write(" };\n\n")

        # Bias
        f.write(f"static const float tox21_b2 = {model.b2[0]:.6f}f;\n\n")

        f.write("#endif /* TOX21_TERNARY_H */\n")

    print(f"Exported to {path}")

# ============================================================================
# MAIN
# ============================================================================
def main():
    print("=" * 60)
    print("  BitNet 1.58-bit GNN Training on Tox21 (Numpy)")
    print("=" * 60)
    print(f"\nEndpoint: {TARGET_ENDPOINT}")
    print(f"Architecture: GNN 2-layer, hidden_dim={HIDDEN_DIM}")
    print(f"Quantization: STE with threshold={TERNARY_THRESHOLD}\n")

    # Load dataset
    print("Loading Tox21...")
    data = load_tox21(DATASET_PATH, TARGET_ENDPOINT)
    print(f"Loaded {len(data)} molecules")

    pos = sum(1 for m in data if m['label'] == 1)
    print(f"Class distribution: {pos} positive ({100*pos/len(data):.1f}%), "
          f"{len(data)-pos} negative ({100*(len(data)-pos)/len(data):.1f}%)")

    # Split
    np.random.shuffle(data)
    split_idx = int(len(data) * TRAIN_SPLIT)
    train_data = data[:split_idx]
    val_data = data[split_idx:]
    print(f"Train: {len(train_data)}, Val: {len(val_data)}\n")

    # Train
    model = TernaryGNN(NUM_ATOM_TYPES, HIDDEN_DIM)
    model = train(model, train_data, val_data, EPOCHS, LEARNING_RATE,
                  use_ternary_epoch=EPOCHS - 20)  # last 20 epochs with QAT

    # Final evaluation with ternary weights
    print("\n--- Final Evaluation (Ternary Weights) ---")
    val_scores, val_labels = [], []
    for mol in val_data:
        score, _ = model.forward(mol['atoms'], mol['adj'], use_ternary=True)
        val_scores.append(score)
        val_labels.append(mol['label'])
    auc = compute_auc(val_labels, val_scores)
    acc = sum(1 for s, l in zip(val_scores, val_labels)
              if (1 if s > 0.5 else 0) == l) / len(val_labels)
    print(f"Val Accuracy:  {acc:.3f}")
    print(f"Val AUC-ROC:   {auc:.3f}")

    # Export
    export_c_header(model, EXPORT_PATH, TERNARY_THRESHOLD)

    return 0

if __name__ == '__main__':
    sys.exit(main())
