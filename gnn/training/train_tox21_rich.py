#!/usr/bin/env python3
"""
BitNet 1.58-bit GNN Training on Tox21 - Rich Features (libsml extracted)

Features extracted by libsml C parser (no RDKit dependency for training):
  atom_type, degree, charge, aromatic, hybridization, Hs, in_ring, multi_bonds

Usage:
  1. Extract: ./extract_features tox21.csv tox21_features.bin NR-AhR
  2. Train:   python3 train_tox21_rich.py
"""

import os, sys, struct
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F
from sklearn.metrics import roc_auc_score

# ============================================================================
# CONFIG
# ============================================================================
FEATURES_PATH = os.path.join(os.path.dirname(__file__), 'tox21_features.bin')
HIDDEN_DIM = 64
NUM_GNN_LAYERS = 3
LEARNING_RATE = 0.001
WEIGHT_DECAY = 1e-5
EPOCHS = 80
SEED = 42
TRAIN_SPLIT = 0.8
DROPOUT = 0.2
TERNARY_THRESHOLD = 0.3
EXPORT_PATH = os.path.join(os.path.dirname(__file__), '../weights/tox21_ternary_rich.h')

torch.manual_seed(SEED)
np.random.seed(SEED)

# Feature encoding sizes (for one-hot expansion)
NUM_ATOM_TYPES = 32
NUM_DEGREE = 7      # 0-6
NUM_CHARGE = 5      # -2..+2
NUM_HYBRID = 5      # SP3, SP2, SP, AROMATIC, UNKNOWN
NUM_HS = 5          # 0-4
NUM_RING_SIZE = 9   # 0-8 (0=no ring)
NUM_AROM_NEIGH = 5  # 0-4
NUM_SINGLE_BONDS = 5  # 0-4
NUM_AROM_BONDS = 5    # 0-4
# Total: 32 + 7 + 5 + 5 + 5 + 9 + 5 + 5 + 5 + 3 booleans = 86
EXPANDED_DIM = (NUM_ATOM_TYPES + NUM_DEGREE + NUM_CHARGE + NUM_HYBRID + NUM_HS +
                NUM_RING_SIZE + NUM_AROM_NEIGH + NUM_SINGLE_BONDS + NUM_AROM_BONDS + 3)

# ============================================================================
# LOAD BINARY FEATURES (extracted by libsml C program)
# ============================================================================
def load_features(path):
    molecules = []
    with open(path, 'rb') as f:
        num_mols, feat_dim = struct.unpack('II', f.read(8))
        print(f"Loading {num_mols} molecules, {feat_dim} raw features/atom")

        for _ in range(num_mols):
            na, label, _pad = struct.unpack('HbB', f.read(4))

            # Atom features: na * feat_dim floats
            raw = np.frombuffer(f.read(na * feat_dim * 4), dtype=np.float32)
            raw = raw.reshape(na, feat_dim)

            # CSR adjacency
            num_edges = struct.unpack('I', f.read(4))[0]
            row_ptr = np.frombuffer(f.read((na + 1) * 4), dtype=np.uint32).copy()
            col_idx = np.frombuffer(f.read(num_edges * 4), dtype=np.uint32).copy()

            # Build normalized adjacency
            adj = np.zeros((na, na), dtype=np.float32)
            for i in range(na):
                for e in range(row_ptr[i], row_ptr[i + 1]):
                    j = col_idx[e]
                    adj[i, j] = 1.0
            adj += np.eye(na, dtype=np.float32)  # self-loops
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0
            adj_norm = adj / degree

            # Expand raw features to one-hot
            x = expand_features(raw)

            molecules.append({
                'x': torch.tensor(x, dtype=torch.float32),
                'adj': torch.tensor(adj_norm, dtype=torch.float32),
                'label': float(label),
            })

    return molecules


def expand_features(raw):
    """Expand raw float features to one-hot encoded vectors."""
    na = raw.shape[0]
    x = np.zeros((na, EXPANDED_DIM), dtype=np.float32)

    for i in range(na):
        offset = 0

        # [0] atom type one-hot (32)
        atype = int(raw[i, 0])
        if 0 <= atype < NUM_ATOM_TYPES:
            x[i, offset + atype] = 1.0
        offset += NUM_ATOM_TYPES

        # [1] degree one-hot (7)
        deg = int(raw[i, 1])
        if 0 <= deg < NUM_DEGREE:
            x[i, offset + deg] = 1.0
        offset += NUM_DEGREE

        # [2] charge one-hot (5: maps -2..+2 to 0..4)
        chg = int(raw[i, 2]) + 2
        if 0 <= chg < NUM_CHARGE:
            x[i, offset + chg] = 1.0
        offset += NUM_CHARGE

        # [4] hybridization one-hot (5)
        hyb = int(raw[i, 4])
        if 0 <= hyb < NUM_HYBRID:
            x[i, offset + hyb] = 1.0
        offset += NUM_HYBRID

        # [5] Hs one-hot (5)
        hs = int(raw[i, 5])
        if 0 <= hs < NUM_HS:
            x[i, offset + hs] = 1.0
        offset += NUM_HS

        # [8] smallest ring size one-hot (9: 0=no ring, 3-8)
        if raw.shape[1] > 8:
            srs = int(raw[i, 8])
            if 0 <= srs < NUM_RING_SIZE:
                x[i, offset + srs] = 1.0
        offset += NUM_RING_SIZE

        # [9] num aromatic neighbors one-hot (5: 0-4)
        if raw.shape[1] > 9:
            an = int(raw[i, 9])
            if 0 <= an < NUM_AROM_NEIGH:
                x[i, offset + an] = 1.0
        offset += NUM_AROM_NEIGH

        # [10] num single bonds one-hot (5: 0-4)
        if raw.shape[1] > 10:
            ns = int(raw[i, 10])
            if 0 <= ns < NUM_SINGLE_BONDS:
                x[i, offset + ns] = 1.0
        offset += NUM_SINGLE_BONDS

        # [11] num aromatic bonds one-hot (5: 0-4)
        if raw.shape[1] > 11:
            nab = int(raw[i, 11])
            if 0 <= nab < NUM_AROM_BONDS:
                x[i, offset + nab] = 1.0
        offset += NUM_AROM_BONDS

        # Booleans
        x[i, offset] = raw[i, 3]  # aromatic
        offset += 1
        x[i, offset] = raw[i, 6]  # in ring
        offset += 1
        x[i, offset] = raw[i, 7] / 3.0  # multi-bond normalized
        offset += 1

    return x


# ============================================================================
# MODEL
# ============================================================================
class TernaryLinear(nn.Module):
    def __init__(self, in_f, out_f):
        super().__init__()
        self.weight = nn.Parameter(torch.randn(out_f, in_f) * np.sqrt(2.0 / in_f))
        self.bias = nn.Parameter(torch.zeros(out_f))
        self.use_ternary = False

    def quantize_ste(self, w):
        w_q = torch.where(w > TERNARY_THRESHOLD, torch.ones_like(w),
              torch.where(w < -TERNARY_THRESHOLD, -torch.ones_like(w),
                          torch.zeros_like(w)))
        return w + (w_q - w).detach()

    def forward(self, x):
        w = self.quantize_ste(self.weight) if self.use_ternary else self.weight
        return F.linear(x, w, self.bias)


class GNNLayer(nn.Module):
    def __init__(self, dim):
        super().__init__()
        self.linear = TernaryLinear(dim, dim)
        self.norm = nn.LayerNorm(dim)

    def forward(self, x, adj):
        h = adj @ x
        h = self.linear(h)
        h = self.norm(h)
        h = F.relu(h)
        return h + x  # residual


class GNNTox21Rich(nn.Module):
    def __init__(self, input_dim, hidden_dim, num_layers):
        super().__init__()
        self.input_proj = nn.Linear(input_dim, hidden_dim)
        self.layers = nn.ModuleList([GNNLayer(hidden_dim) for _ in range(num_layers)])
        self.dropout = nn.Dropout(DROPOUT)
        self.readout = TernaryLinear(hidden_dim, 1)

    def forward(self, x, adj):
        h = F.relu(self.input_proj(x))
        h = self.dropout(h)
        for layer in self.layers:
            h = layer(h, adj)
            h = self.dropout(h)
        h_graph = h.mean(dim=0, keepdim=True)
        return self.readout(h_graph).squeeze()


# ============================================================================
# TRAINING
# ============================================================================
def train_epoch(model, data, optimizer, pos_weight, use_ternary=False):
    model.train()
    for m in model.modules():
        if isinstance(m, TernaryLinear):
            m.use_ternary = use_ternary

    np.random.shuffle(data)
    total_loss, correct = 0.0, 0
    criterion = nn.BCEWithLogitsLoss(pos_weight=pos_weight)

    for mol in data:
        optimizer.zero_grad()
        logit = model(mol['x'], mol['adj'])
        label = torch.tensor(mol['label'])
        loss = criterion(logit, label)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
        optimizer.step()
        total_loss += loss.item()
        if (1 if logit.item() > 0 else 0) == int(mol['label']):
            correct += 1

    return total_loss / len(data), correct / len(data)


@torch.no_grad()
def evaluate(model, data, use_ternary=False):
    model.eval()
    for m in model.modules():
        if isinstance(m, TernaryLinear):
            m.use_ternary = use_ternary

    scores, labels = [], []
    for mol in data:
        logit = model(mol['x'], mol['adj'])
        scores.append(torch.sigmoid(logit).item())
        labels.append(int(mol['label']))

    acc = sum(1 for s, l in zip(scores, labels) if (1 if s > 0.5 else 0) == l) / len(labels)
    try:
        auc = roc_auc_score(labels, scores)
    except ValueError:
        auc = 0.5
    return acc, auc


# ============================================================================
# EXPORT
# ============================================================================
def pack16_ternary(w16):
    packed = 0
    for i, w in enumerate(w16):
        code = 0 if w == -1 else (1 if w == 0 else 2)
        packed |= (code << (i * 2))
    return packed

def export_c_header(model, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    def quantize(W):
        return np.where(W > TERNARY_THRESHOLD, 1,
               np.where(W < -TERNARY_THRESHOLD, -1, 0)).astype(np.int8)

    W_proj = model.input_proj.weight.detach().numpy()
    b_proj = model.input_proj.bias.detach().numpy()
    W_ro = quantize(model.readout.weight.detach().numpy())
    b_ro = model.readout.bias.detach().numpy()

    layer_data = []
    for layer in model.layers:
        W = quantize(layer.linear.weight.detach().numpy())
        b = layer.linear.bias.detach().numpy()
        ln_w = layer.norm.weight.detach().numpy()
        ln_b = layer.norm.bias.detach().numpy()
        nz = np.count_nonzero(W)
        print(f"  Layer sparsity: {100*(1-nz/W.size):.0f}% zeros")
        layer_data.append((W, b, ln_w, ln_b))

    with open(path, 'w') as f:
        f.write(f"/* Tox21 NR-AhR Rich Features - {NUM_GNN_LAYERS}L GNN, "
                f"hidden={HIDDEN_DIM}, input={EXPANDED_DIM} */\n")
        f.write("#ifndef TOX21_TERNARY_RICH_H\n#define TOX21_TERNARY_RICH_H\n\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"#define TOX21R_INPUT_DIM {EXPANDED_DIM}\n")
        f.write(f"#define TOX21R_HIDDEN_DIM {HIDDEN_DIM}\n")
        f.write(f"#define TOX21R_NUM_LAYERS {NUM_GNN_LAYERS}\n\n")

        # Input projection (float)
        f.write(f"static const float tox21r_proj_w[{HIDDEN_DIM}][{EXPANDED_DIM}] = {{\n")
        for row in range(HIDDEN_DIM):
            vals = ', '.join(f'{W_proj[row,c]:.4f}f' for c in range(EXPANDED_DIM))
            f.write(f"    {{ {vals} }},\n")
        f.write("};\n")
        f.write(f"static const float tox21r_proj_b[{HIDDEN_DIM}] = {{ ")
        f.write(', '.join(f'{b_proj[i]:.4f}f' for i in range(HIDDEN_DIM)))
        f.write(" };\n\n")

        # GNN layers (ternary)
        ppw = (HIDDEN_DIM + 15) // 16
        for li, (W, b, ln_w, ln_b) in enumerate(layer_data):
            f.write(f"static const uint32_t tox21r_l{li}_w[{HIDDEN_DIM}][{ppw}] = {{\n")
            for row in range(HIDDEN_DIM):
                vals = []
                for p in range(ppw):
                    s, e = p*16, min(p*16+16, HIDDEN_DIM)
                    chunk = np.zeros(16, dtype=np.int8)
                    chunk[:e-s] = W[row, s:e]
                    vals.append(f"0x{pack16_ternary(chunk):08X}")
                f.write(f"    {{ {', '.join(vals)} }},\n")
            f.write("};\n")
            f.write(f"static const float tox21r_l{li}_b[{HIDDEN_DIM}] = {{ ")
            f.write(', '.join(f'{b[i]:.4f}f' for i in range(HIDDEN_DIM)))
            f.write(" };\n")
            f.write(f"static const float tox21r_l{li}_ln_w[{HIDDEN_DIM}] = {{ ")
            f.write(', '.join(f'{ln_w[i]:.4f}f' for i in range(HIDDEN_DIM)))
            f.write(" };\n")
            f.write(f"static const float tox21r_l{li}_ln_b[{HIDDEN_DIM}] = {{ ")
            f.write(', '.join(f'{ln_b[i]:.4f}f' for i in range(HIDDEN_DIM)))
            f.write(" };\n\n")

        # Readout
        vals = []
        w_flat = W_ro.flatten()
        for p in range((HIDDEN_DIM+15)//16):
            s, e = p*16, min(p*16+16, HIDDEN_DIM)
            chunk = np.zeros(16, dtype=np.int8)
            chunk[:e-s] = w_flat[s:e]
            vals.append(f"0x{pack16_ternary(chunk):08X}")
        f.write(f"static const uint32_t tox21r_ro_w[{(HIDDEN_DIM+15)//16}] = {{ {', '.join(vals)} }};\n")
        f.write(f"static const float tox21r_ro_b = {b_ro[0]:.6f}f;\n\n")
        f.write("#endif\n")

    print(f"Exported to {path}")


# ============================================================================
# MAIN
# ============================================================================
def main():
    print("=" * 60)
    print("  BitNet 1.58-bit GNN - Rich Features (libsml + PyTorch)")
    print("=" * 60)
    print(f"\nFeatures extracted by libsml (no RDKit)")
    print(f"Architecture: {NUM_GNN_LAYERS}-layer GNN, hidden={HIDDEN_DIM}, "
          f"input={EXPANDED_DIM}")
    print(f"Extras: residual, LayerNorm, dropout={DROPOUT}, class weighting\n")

    data = load_features(FEATURES_PATH)
    pos = sum(1 for m in data if m['label'] == 1)
    neg = len(data) - pos
    pos_weight = torch.tensor(neg / pos)
    print(f"Class: {pos} pos ({100*pos/len(data):.1f}%), {neg} neg")
    print(f"Pos weight: {pos_weight.item():.2f}\n")

    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]

    model = GNNTox21Rich(EXPANDED_DIM, HIDDEN_DIM, NUM_GNN_LAYERS)
    params = sum(p.numel() for p in model.parameters())
    print(f"Parameters: {params:,}")
    print(f"Train: {len(train_data)}, Val: {len(val_data)}\n")

    optimizer = torch.optim.Adam(model.parameters(), lr=LEARNING_RATE,
                                  weight_decay=WEIGHT_DECAY)
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(optimizer, T_max=EPOCHS)

    qat_start = EPOCHS - 25
    best_auc = 0.0
    best_state = None

    for epoch in range(EPOCHS):
        use_ternary = (epoch >= qat_start)
        loss, train_acc = train_epoch(model, train_data, optimizer, pos_weight, use_ternary)
        scheduler.step()
        val_acc, val_auc = evaluate(model, val_data, use_ternary)

        if (epoch + 1) % 10 == 0 or epoch == 0 or (use_ternary and (epoch+1) % 5 == 0):
            marker = " [QAT]" if use_ternary else ""
            print(f"Epoch {epoch+1:3d}/{EPOCHS} | "
                  f"Loss: {loss:.4f} | Train: {train_acc:.3f} | "
                  f"Val: {val_acc:.3f} | AUC: {val_auc:.3f}{marker}")

        if val_auc > best_auc:
            best_auc = val_auc
            best_state = {k: v.clone() for k, v in model.state_dict().items()}

    if best_state:
        model.load_state_dict(best_state)

    print(f"\n--- Final (Best Model, Ternary) ---")
    val_acc, val_auc = evaluate(model, val_data, use_ternary=True)
    print(f"Val Accuracy:  {val_acc:.3f}")
    print(f"Val AUC-ROC:   {val_auc:.3f}")
    print(f"Best AUC:      {best_auc:.3f}")

    print(f"\n--- Comparison ---")
    print(f"Numpy baseline (hidden=16, type-only):    AUC 0.665")
    print(f"PyTorch basic (hidden=64, type-only):     AUC 0.739")
    print(f"PyTorch rich (hidden={HIDDEN_DIM}, {NUM_GNN_LAYERS}L, libsml): AUC {best_auc:.3f}")

    export_c_header(model, EXPORT_PATH)
    return 0

if __name__ == '__main__':
    sys.exit(main())
