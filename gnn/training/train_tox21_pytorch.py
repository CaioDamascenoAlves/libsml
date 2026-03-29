#!/usr/bin/env python3
"""
BitNet 1.58-bit GNN Training on Tox21 (PyTorch)

Compares with numpy baseline. Uses proper autograd, batch training,
and sklearn AUC-ROC for evaluation.

Usage: python3 train_tox21_pytorch.py
"""

import os
import sys
import csv
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F
from sklearn.metrics import roc_auc_score

from rdkit import RDLogger
RDLogger.DisableLog('rdApp.*')
from rdkit import Chem

# ============================================================================
# CONFIG
# ============================================================================
DATASET_PATH = os.path.join(os.path.dirname(__file__),
    '../../benchmarks/datasets/tox21/tox21.csv')
TARGET_ENDPOINT = 'NR-AhR'
HIDDEN_DIM = 64
NUM_ATOM_TYPES = 32
LEARNING_RATE = 0.001
EPOCHS = 100
BATCH_SIZE = 128
SEED = 42
TRAIN_SPLIT = 0.8
TERNARY_THRESHOLD = 0.3
EXPORT_PATH = os.path.join(os.path.dirname(__file__),
    '../weights/tox21_ternary_pt.h')

torch.manual_seed(SEED)
np.random.seed(SEED)

# ============================================================================
# DATASET
# ============================================================================
def load_tox21(path, endpoint):
    molecules = []
    with open(path) as f:
        reader = csv.DictReader(f)
        for row in reader:
            label_str = row[endpoint]
            if label_str not in ('0', '1'):
                continue
            mol = Chem.MolFromSmiles(row['smiles'])
            if mol is None:
                continue

            atom_types = []
            for atom in mol.GetAtoms():
                atom_types.append(min(atom.GetAtomicNum(), NUM_ATOM_TYPES - 1))

            n = len(atom_types)
            adj = np.zeros((n, n), dtype=np.float32)
            for bond in mol.GetBonds():
                i, j = bond.GetBeginAtomIdx(), bond.GetEndAtomIdx()
                adj[i, j] = 1.0
                adj[j, i] = 1.0
            adj += np.eye(n, dtype=np.float32)
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0
            adj_norm = adj / degree

            molecules.append({
                'atoms': torch.tensor(atom_types, dtype=torch.long),
                'adj': torch.tensor(adj_norm, dtype=torch.float32),
                'label': float(label_str),
            })
    return molecules

# ============================================================================
# MODEL
# ============================================================================
class TernaryLinear(nn.Module):
    """Linear layer with Straight-Through Estimator for ternary quantization."""
    def __init__(self, in_features, out_features):
        super().__init__()
        self.weight = nn.Parameter(torch.randn(out_features, in_features) *
                                    np.sqrt(2.0 / in_features))
        self.bias = nn.Parameter(torch.zeros(out_features))
        self.use_ternary = False

    def quantize_ste(self, w):
        """Forward: quantize. Backward: straight-through (gradient passes as-is)."""
        w_q = torch.where(w > TERNARY_THRESHOLD, torch.ones_like(w),
              torch.where(w < -TERNARY_THRESHOLD, -torch.ones_like(w),
                          torch.zeros_like(w)))
        return w + (w_q - w).detach()  # STE trick

    def forward(self, x):
        w = self.quantize_ste(self.weight) if self.use_ternary else self.weight
        return F.linear(x, w, self.bias)


class GNNTox21(nn.Module):
    """
    2-layer GNN for molecular property prediction.
    Layer 1: Embedding + Message Passing + ReLU
    Layer 2: Mean Pooling + Ternary Linear -> Score
    """
    def __init__(self, num_types, hidden_dim):
        super().__init__()
        self.embed = nn.Embedding(num_types, hidden_dim)
        self.mp_linear = TernaryLinear(hidden_dim, hidden_dim)
        self.readout = TernaryLinear(hidden_dim, 1)

    def forward(self, atoms, adj):
        # Embedding
        x = self.embed(atoms)  # (n, hidden_dim)

        # Message passing: aggregate neighbor features + transform
        h = adj @ x  # (n, hidden_dim)
        h = self.mp_linear(h)
        h = F.relu(h)

        # Readout: mean pooling + linear
        h_graph = h.mean(dim=0, keepdim=True)  # (1, hidden_dim)
        logit = self.readout(h_graph)  # (1, 1)
        return logit.squeeze()


# ============================================================================
# TRAINING
# ============================================================================
def train_epoch(model, data, optimizer, use_ternary=False):
    model.train()
    for layer in [model.mp_linear, model.readout]:
        layer.use_ternary = use_ternary

    np.random.shuffle(data)
    total_loss = 0.0
    correct = 0

    for mol in data:
        optimizer.zero_grad()
        logit = model(mol['atoms'], mol['adj'])
        label = torch.tensor(mol['label'])
        loss = F.binary_cross_entropy_with_logits(logit, label)
        loss.backward()
        optimizer.step()

        total_loss += loss.item()
        pred = 1 if logit.item() > 0 else 0
        if pred == int(mol['label']):
            correct += 1

    return total_loss / len(data), correct / len(data)


@torch.no_grad()
def evaluate(model, data, use_ternary=False):
    model.eval()
    for layer in [model.mp_linear, model.readout]:
        layer.use_ternary = use_ternary

    scores, labels = [], []
    correct = 0

    for mol in data:
        logit = model(mol['atoms'], mol['adj'])
        prob = torch.sigmoid(logit).item()
        scores.append(prob)
        labels.append(int(mol['label']))
        if (1 if prob > 0.5 else 0) == int(mol['label']):
            correct += 1

    acc = correct / len(data)
    try:
        auc = roc_auc_score(labels, scores)
    except ValueError:
        auc = 0.5
    return acc, auc


# ============================================================================
# EXPORT
# ============================================================================
def pack16_ternary(weights_16):
    packed = 0
    for i, w in enumerate(weights_16):
        if w == -1: code = 0
        elif w == 0: code = 1
        else: code = 2
        packed |= (code << (i * 2))
    return packed

def export_c_header(model, path, threshold):
    """Export ternary weights as C header."""
    # Extract weights
    W_mp = model.mp_linear.weight.detach().numpy()
    b_mp = model.mp_linear.bias.detach().numpy()
    W_ro = model.readout.weight.detach().numpy()
    b_ro = model.readout.bias.detach().numpy()
    W_embed = model.embed.weight.detach().numpy()

    # Quantize
    def quantize(W):
        return np.where(W > threshold, 1, np.where(W < -threshold, -1, 0)).astype(np.int8)

    W_mp_q = quantize(W_mp)
    W_ro_q = quantize(W_ro)

    mp_nz = np.count_nonzero(W_mp_q)
    ro_nz = np.count_nonzero(W_ro_q)
    print(f"\nW_mp sparsity: {100*(1-mp_nz/W_mp_q.size):.1f}% zeros")
    print(f"W_ro sparsity: {100*(1-ro_nz/W_ro_q.size):.1f}% zeros")

    os.makedirs(os.path.dirname(path), exist_ok=True)

    with open(path, 'w') as f:
        f.write("/**\n")
        f.write(f" * Auto-generated ternary weights for Tox21 {TARGET_ENDPOINT} (PyTorch)\n")
        f.write(f" * Architecture: GNN 2-layer, hidden_dim={HIDDEN_DIM}\n")
        f.write(f" * Quantization threshold: {threshold}\n")
        f.write(" */\n")
        f.write("#ifndef TOX21_TERNARY_PT_H\n")
        f.write("#define TOX21_TERNARY_PT_H\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"#define TOX21_PT_NUM_ATOM_TYPES {NUM_ATOM_TYPES}\n")
        f.write(f"#define TOX21_PT_HIDDEN_DIM {HIDDEN_DIM}\n")
        f.write(f"#define TOX21_PT_TARGET \"{TARGET_ENDPOINT}\"\n\n")

        # Embedding (float, not quantized -- used on GPU)
        f.write(f"/* Embedding: {NUM_ATOM_TYPES} x {HIDDEN_DIM} floats */\n")
        f.write(f"static const float tox21_pt_embed[{NUM_ATOM_TYPES}][{HIDDEN_DIM}] = {{\n")
        for t in range(NUM_ATOM_TYPES):
            vals = ', '.join(f'{W_embed[t,i]:.4f}f' for i in range(HIDDEN_DIM))
            f.write(f"    {{ {vals} }},\n")
        f.write("};\n\n")

        # Message passing weights (ternary packed)
        packed_per_row = (HIDDEN_DIM + 15) // 16
        f.write(f"/* W_mp: {HIDDEN_DIM} x {HIDDEN_DIM} = {W_mp_q.size} weights (ternary) */\n")
        f.write(f"static const uint32_t tox21_pt_w_mp[{HIDDEN_DIM}][{packed_per_row}] = {{\n")
        for row in range(HIDDEN_DIM):
            vals = []
            for p in range(packed_per_row):
                start = p * 16
                end = min(start + 16, HIDDEN_DIM)
                chunk = np.zeros(16, dtype=np.int8)
                chunk[:end-start] = W_mp_q[row, start:end]
                vals.append(f"0x{pack16_ternary(chunk):08X}")
            f.write(f"    {{ {', '.join(vals)} }},\n")
        f.write("};\n\n")

        # MP bias
        f.write(f"static const float tox21_pt_b_mp[{HIDDEN_DIM}] = {{\n    ")
        f.write(', '.join(f'{b_mp[i]:.6f}f' for i in range(HIDDEN_DIM)))
        f.write("\n};\n\n")

        # Readout weights (ternary packed)
        f.write(f"/* W_readout: 1 x {HIDDEN_DIM} = {W_ro_q.size} weights (ternary) */\n")
        packed_ro = (HIDDEN_DIM + 15) // 16
        vals = []
        w_flat = W_ro_q.flatten()
        for p in range(packed_ro):
            start = p * 16
            end = min(start + 16, HIDDEN_DIM)
            chunk = np.zeros(16, dtype=np.int8)
            chunk[:end-start] = w_flat[start:end]
            vals.append(f"0x{pack16_ternary(chunk):08X}")
        f.write(f"static const uint32_t tox21_pt_w_ro[{packed_ro}] = {{ {', '.join(vals)} }};\n\n")

        # Readout bias
        f.write(f"static const float tox21_pt_b_ro = {b_ro[0]:.6f}f;\n\n")

        f.write("#endif /* TOX21_TERNARY_PT_H */\n")

    print(f"Exported to {path}")


# ============================================================================
# MAIN
# ============================================================================
def main():
    print("=" * 60)
    print("  BitNet 1.58-bit GNN Training on Tox21 (PyTorch)")
    print("=" * 60)
    print(f"\nEndpoint: {TARGET_ENDPOINT}")
    print(f"Architecture: GNN 2-layer, hidden_dim={HIDDEN_DIM}")
    print(f"Optimizer: Adam, lr={LEARNING_RATE}")
    print(f"QAT epochs: last 30 of {EPOCHS}\n")

    data = load_tox21(DATASET_PATH, TARGET_ENDPOINT)
    print(f"Loaded {len(data)} molecules")

    pos = sum(1 for m in data if m['label'] == 1)
    print(f"Class: {pos} pos ({100*pos/len(data):.1f}%), {len(data)-pos} neg\n")

    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]
    print(f"Train: {len(train_data)}, Val: {len(val_data)}\n")

    model = GNNTox21(NUM_ATOM_TYPES, HIDDEN_DIM)
    optimizer = torch.optim.Adam(model.parameters(), lr=LEARNING_RATE)

    qat_start = EPOCHS - 30
    best_auc = 0.0

    for epoch in range(EPOCHS):
        use_ternary = (epoch >= qat_start)
        loss, train_acc = train_epoch(model, train_data, optimizer, use_ternary)
        val_acc, val_auc = evaluate(model, val_data, use_ternary)

        marker = " [QAT]" if use_ternary else ""
        if (epoch + 1) % 10 == 0 or epoch == 0 or use_ternary:
            print(f"Epoch {epoch+1:3d}/{EPOCHS} | "
                  f"Loss: {loss:.4f} | "
                  f"Train: {train_acc:.3f} | "
                  f"Val: {val_acc:.3f} | "
                  f"AUC: {val_auc:.3f}{marker}")

        if val_auc > best_auc:
            best_auc = val_auc

    # Final ternary evaluation
    print(f"\n--- Final Evaluation (Ternary) ---")
    val_acc, val_auc = evaluate(model, val_data, use_ternary=True)
    print(f"Val Accuracy:  {val_acc:.3f}")
    print(f"Val AUC-ROC:   {val_auc:.3f}")
    print(f"Best AUC:      {best_auc:.3f}")

    export_c_header(model, EXPORT_PATH, TERNARY_THRESHOLD)
    return 0

if __name__ == '__main__':
    sys.exit(main())
