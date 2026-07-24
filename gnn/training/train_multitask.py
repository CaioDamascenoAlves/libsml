#!/usr/bin/env python3
"""
Multi-task BitNet 1.58-bit GNN on all 12 Tox21 endpoints.

Shared GCN encoder (identical to single-task baseline) + 12 linear heads.
Masked BCE loss: molecules with missing labels contribute only to endpoints
they have valid labels for. Per-endpoint pos_weight for class imbalance.

Reads features from ALL.bin (produced by extract_features ALL mode).

Usage: python3 train_multitask.py
"""

import os, struct, subprocess, time
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F
from sklearn.metrics import roc_auc_score

DATASET_PATH = os.path.join(os.path.dirname(__file__),
    '../../benchmarks/datasets/tox21/tox21.csv')
LIBSML_BIN = os.path.join(os.path.dirname(__file__), 'extract_features')
FEATURES_DIR = os.path.join(os.path.dirname(__file__), 'features_cache')

ENDPOINTS = [
    'NR-AR', 'NR-AR-LBD', 'NR-AhR', 'NR-Aromatase',
    'NR-ER', 'NR-ER-LBD', 'NR-PPAR-gamma',
    'SR-ARE', 'SR-ATAD5', 'SR-HSE', 'SR-MMP', 'SR-p53',
]
NUM_TASKS = len(ENDPOINTS)

# Single-task baselines for delta comparison (from train_all_endpoints.py
# at the same architecture, seed 42, 80 epochs, QAT last 25).
# These were the reported results the user produced most recently.
BASELINE_GCN = {
    'NR-AhR': 0.882,
}

HIDDEN_DIM = 64
NUM_LAYERS = 3
EPOCHS = 120
LR = 0.001
SEED = 42
TRAIN_SPLIT = 0.8
DROPOUT = 0.2
TERNARY_THRESHOLD = 0.3

# QAT schedule (gradual straight-through):
#   epochs [0, QAT_RAMP_START)         : alpha = 0  (float)
#   epochs [QAT_RAMP_START, QAT_FULL)  : alpha linear 0 -> 1
#   epochs [QAT_FULL, EPOCHS)          : alpha = 1  (ternary)
QAT_RAMP_START = 55
QAT_FULL = 95

NUM_ATOM_TYPES = 32
NUM_DEGREE = 7
NUM_CHARGE = 5
NUM_HYBRID = 5
NUM_HS = 5
NUM_RING_SIZE = 9
NUM_AROM_NEIGH = 5
NUM_SINGLE_BONDS = 5
NUM_AROM_BONDS = 5
EXPANDED_DIM = (NUM_ATOM_TYPES + NUM_DEGREE + NUM_CHARGE + NUM_HYBRID + NUM_HS +
                NUM_RING_SIZE + NUM_AROM_NEIGH + NUM_SINGLE_BONDS + NUM_AROM_BONDS + 3)


def expand_features(raw):
    na = raw.shape[0]
    x = np.zeros((na, EXPANDED_DIM), dtype=np.float32)
    for i in range(na):
        offset = 0
        atype = int(raw[i, 0])
        if 0 <= atype < NUM_ATOM_TYPES: x[i, offset + atype] = 1.0
        offset += NUM_ATOM_TYPES
        deg = int(raw[i, 1])
        if 0 <= deg < NUM_DEGREE: x[i, offset + deg] = 1.0
        offset += NUM_DEGREE
        chg = int(raw[i, 2]) + 2
        if 0 <= chg < NUM_CHARGE: x[i, offset + chg] = 1.0
        offset += NUM_CHARGE
        hyb = int(raw[i, 4])
        if 0 <= hyb < NUM_HYBRID: x[i, offset + hyb] = 1.0
        offset += NUM_HYBRID
        hs = int(raw[i, 5])
        if 0 <= hs < NUM_HS: x[i, offset + hs] = 1.0
        offset += NUM_HS
        srs = int(raw[i, 8])
        if 0 <= srs < NUM_RING_SIZE: x[i, offset + srs] = 1.0
        offset += NUM_RING_SIZE
        an = int(raw[i, 9])
        if 0 <= an < NUM_AROM_NEIGH: x[i, offset + an] = 1.0
        offset += NUM_AROM_NEIGH
        ns = int(raw[i, 10])
        if 0 <= ns < NUM_SINGLE_BONDS: x[i, offset + ns] = 1.0
        offset += NUM_SINGLE_BONDS
        nab = int(raw[i, 11])
        if 0 <= nab < NUM_AROM_BONDS: x[i, offset + nab] = 1.0
        offset += NUM_AROM_BONDS
        x[i, offset] = raw[i, 3]
        x[i, offset + 1] = raw[i, 6]
        x[i, offset + 2] = raw[i, 7] / 3.0
    return x


def extract_and_load():
    os.makedirs(FEATURES_DIR, exist_ok=True)
    bin_path = os.path.join(FEATURES_DIR, 'ALL.bin')
    if not os.path.exists(bin_path):
        subprocess.run([LIBSML_BIN, DATASET_PATH, bin_path, 'ALL'],
                       capture_output=True, timeout=60)
    molecules = []
    with open(bin_path, 'rb') as f:
        num_mols, feat_dim, num_endpoints = struct.unpack('III', f.read(12))
        assert num_endpoints == NUM_TASKS
        for _ in range(num_mols):
            na, _pad16 = struct.unpack('HH', f.read(4))
            labels = np.frombuffer(f.read(NUM_TASKS), dtype=np.int8).copy()
            raw = np.frombuffer(f.read(na * feat_dim * 4),
                                dtype=np.float32).reshape(na, feat_dim)
            num_edges = struct.unpack('I', f.read(4))[0]
            row_ptr = np.frombuffer(f.read((na + 1) * 4), dtype=np.uint32).copy()
            col_idx = np.frombuffer(f.read(num_edges * 4), dtype=np.uint32).copy()
            _bond_types = f.read(num_edges)  # unused in GCN

            adj = np.zeros((na, na), dtype=np.float32)
            for i in range(na):
                for e in range(row_ptr[i], row_ptr[i + 1]):
                    adj[i, col_idx[e]] = 1.0
            adj += np.eye(na, dtype=np.float32)
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0

            x = expand_features(raw)
            mask = (labels >= 0).astype(np.float32)
            y = np.where(labels >= 0, labels, 0).astype(np.float32)
            molecules.append({
                'x': torch.tensor(x, dtype=torch.float32),
                'adj': torch.tensor(adj / degree, dtype=torch.float32),
                'y': torch.tensor(y, dtype=torch.float32),
                'mask': torch.tensor(mask, dtype=torch.float32),
            })
    return molecules


class TernaryLinear(nn.Module):
    def __init__(self, in_f, out_f):
        super().__init__()
        self.weight = nn.Parameter(torch.randn(out_f, in_f) * np.sqrt(2.0 / in_f))
        self.bias = nn.Parameter(torch.zeros(out_f))
        # qat_alpha in [0, 1]: 0 = full float, 1 = full ternary (straight-through)
        self.qat_alpha = 0.0
    def forward(self, x):
        w = self.weight
        if self.qat_alpha > 0.0:
            w_q = torch.where(w > TERNARY_THRESHOLD, torch.ones_like(w),
                  torch.where(w < -TERNARY_THRESHOLD, -torch.ones_like(w),
                              torch.zeros_like(w)))
            # Gradual straight-through: interpolate between float and ternary.
            w_ste = w + (w_q - w).detach()
            w = (1.0 - self.qat_alpha) * w + self.qat_alpha * w_ste
        return F.linear(x, w, self.bias)


class GNNLayer(nn.Module):
    def __init__(self, dim):
        super().__init__()
        self.linear = TernaryLinear(dim, dim)
        self.norm = nn.LayerNorm(dim)
    def forward(self, x, adj):
        return F.relu(self.norm(self.linear(adj @ x))) + x


class MultitaskGNN(nn.Module):
    def __init__(self, input_dim, hidden_dim, num_layers, num_tasks):
        super().__init__()
        self.proj = nn.Linear(input_dim, hidden_dim)
        self.layers = nn.ModuleList([GNNLayer(hidden_dim) for _ in range(num_layers)])
        self.drop = nn.Dropout(DROPOUT)
        # Shared readout trunk, then per-task heads (ternary linears).
        self.heads = nn.ModuleList([TernaryLinear(hidden_dim, 1) for _ in range(num_tasks)])

    def forward(self, x, adj):
        h = self.drop(F.relu(self.proj(x)))
        for layer in self.layers:
            h = self.drop(layer(h, adj))
        g = h.mean(dim=0, keepdim=True)  # [1, hidden]
        logits = torch.cat([head(g) for head in self.heads], dim=1).squeeze(0)
        return logits  # [num_tasks]


def compute_pos_weights(train_data):
    pos = np.zeros(NUM_TASKS)
    neg = np.zeros(NUM_TASKS)
    for m in train_data:
        y = m['y'].numpy()
        mask = m['mask'].numpy()
        pos += (y * mask)
        neg += ((1.0 - y) * mask)
    pw = neg / np.maximum(pos, 1.0)
    return torch.tensor(pw, dtype=torch.float32), pos, neg


def main():
    print("=" * 78)
    print("  Multi-task BitNet 1.58-bit GCN - Tox21 (12 endpoints, shared encoder)")
    print("=" * 78)

    torch.manual_seed(SEED)
    np.random.seed(SEED)

    print("\nLoading ALL.bin...")
    data = extract_and_load()
    print(f"  {len(data)} molecules (any-label)")

    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]

    pos_weights, pos_counts, neg_counts = compute_pos_weights(train_data)
    print(f"  Train: {len(train_data)}  Val: {len(val_data)}")
    print(f"  Per-endpoint train coverage (valid labels):")
    for k, ep in enumerate(ENDPOINTS):
        total = int(pos_counts[k] + neg_counts[k])
        print(f"    {ep:<20} {total:>5}  ({int(pos_counts[k])}+ / {int(neg_counts[k])}-)")

    model = MultitaskGNN(EXPANDED_DIM, HIDDEN_DIM, NUM_LAYERS, NUM_TASKS)
    n_params = sum(p.numel() for p in model.parameters())
    print(f"\nModel: {NUM_LAYERS}L GCN shared + {NUM_TASKS} ternary heads")
    print(f"  hidden={HIDDEN_DIM}, input={EXPANDED_DIM}, params={n_params}")

    optimizer = torch.optim.Adam(model.parameters(), lr=LR, weight_decay=1e-5)
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(optimizer, T_max=EPOCHS)

    import copy
    best_ternary_mean = 0.0
    best_ternary_epoch = -1
    best_ternary_state = None
    best_ternary_aucs = np.full(NUM_TASKS, np.nan)
    best_float_mean = 0.0
    t0 = time.time()

    for epoch in range(EPOCHS):
        model.train()
        if epoch < QAT_RAMP_START:
            alpha = 0.0
        elif epoch < QAT_FULL:
            alpha = (epoch - QAT_RAMP_START + 1) / (QAT_FULL - QAT_RAMP_START)
        else:
            alpha = 1.0
        for m in model.modules():
            if isinstance(m, TernaryLinear):
                m.qat_alpha = alpha
        np.random.shuffle(train_data)

        for mol in train_data:
            optimizer.zero_grad()
            logits = model(mol['x'], mol['adj'])  # [NUM_TASKS]
            # Masked weighted BCE.
            bce = F.binary_cross_entropy_with_logits(
                logits, mol['y'], reduction='none',
                pos_weight=pos_weights)
            loss_vec = bce * mol['mask']
            denom = mol['mask'].sum().clamp(min=1.0)
            loss = loss_vec.sum() / denom
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
        scheduler.step()

        # Validation AUC per endpoint.
        model.eval()
        scores = [[] for _ in range(NUM_TASKS)]
        labels_list = [[] for _ in range(NUM_TASKS)]
        with torch.no_grad():
            for mol in val_data:
                lg = torch.sigmoid(model(mol['x'], mol['adj'])).numpy()
                m = mol['mask'].numpy()
                y = mol['y'].numpy()
                for k in range(NUM_TASKS):
                    if m[k] > 0:
                        scores[k].append(lg[k])
                        labels_list[k].append(int(y[k]))

        aucs = np.full(NUM_TASKS, np.nan)
        for k in range(NUM_TASKS):
            if len(set(labels_list[k])) == 2:
                try:
                    aucs[k] = roc_auc_score(labels_list[k], scores[k])
                except Exception:
                    pass
        mean_auc = np.nanmean(aucs)

        # Track best float (pre-QAT) and best fully-ternary checkpoints
        # separately so production metric reflects the ternary model.
        if alpha == 0.0 and mean_auc > best_float_mean:
            best_float_mean = mean_auc
        if alpha == 1.0 and mean_auc > best_ternary_mean:
            best_ternary_mean = mean_auc
            best_ternary_epoch = epoch + 1
            best_ternary_aucs = aucs.copy()
            best_ternary_state = copy.deepcopy(model.state_dict())

        phase = "float" if alpha == 0.0 else ("ramp" if alpha < 1.0 else "TERN")
        print(f"  epoch {epoch+1:3d}/{EPOCHS} [{phase} a={alpha:.2f}]  "
              f"mean={mean_auc:.4f}  best_float={best_float_mean:.4f}  "
              f"best_tern={best_ternary_mean:.4f}")

    elapsed = time.time() - t0

    # Restore best fully-ternary checkpoint and report its metrics.
    if best_ternary_state is not None:
        model.load_state_dict(best_ternary_state)
        for m in model.modules():
            if isinstance(m, TernaryLinear):
                m.qat_alpha = 1.0

    print("\n" + "=" * 78)
    print("  BEST TERNARY CHECKPOINT (single epoch snapshot, alpha=1)")
    print("=" * 78)
    print(f"  Best ternary epoch: {best_ternary_epoch}/{EPOCHS}  "
          f"mean_auc={best_ternary_mean:.4f}")
    print(f"  Best float   epoch mean (pre-QAT): {best_float_mean:.4f}")
    print(f"\n  {'Endpoint':<20} {'This epoch':>12} {'Baseline':>12} {'Delta':>10}")
    print("  " + "-" * 56)
    for k, ep in enumerate(ENDPOINTS):
        base = BASELINE_GCN.get(ep, None)
        base_str = f"{base:.4f}" if base is not None else "  --  "
        val = best_ternary_aucs[k]
        if base is not None and not np.isnan(val):
            delta_str = f"{val - base:+.4f}"
        else:
            delta_str = "  --  "
        val_str = f"{val:.4f}" if not np.isnan(val) else "  nan "
        print(f"  {ep:<20} {val_str:>12} {base_str:>12} {delta_str:>10}")
    print("  " + "-" * 56)
    print(f"  {'MEAN AUC':<20} {np.nanmean(best_ternary_aucs):>12.4f}")
    print(f"\n  Time: {elapsed:.0f}s")
    print("=" * 78)


if __name__ == '__main__':
    main()
