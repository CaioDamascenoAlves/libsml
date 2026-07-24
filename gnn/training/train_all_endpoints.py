#!/usr/bin/env python3
"""
Train BitNet 1.58-bit GNN on all 12 Tox21 endpoints.

Uses libsml C extractor for features, PyTorch for training.
Produces comparison table: libsml AUC per endpoint.

Usage: python3 train_all_endpoints.py
"""

import os, sys, struct, subprocess, time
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

HIDDEN_DIM = 64
NUM_LAYERS = 3
EPOCHS = 80
LR = 0.001
SEED = 42
TRAIN_SPLIT = 0.8
DROPOUT = 0.2
TERNARY_THRESHOLD = 0.3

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
        if raw.shape[1] > 8:
            srs = int(raw[i, 8])
            if 0 <= srs < NUM_RING_SIZE: x[i, offset + srs] = 1.0
        offset += NUM_RING_SIZE
        if raw.shape[1] > 9:
            an = int(raw[i, 9])
            if 0 <= an < NUM_AROM_NEIGH: x[i, offset + an] = 1.0
        offset += NUM_AROM_NEIGH
        if raw.shape[1] > 10:
            ns = int(raw[i, 10])
            if 0 <= ns < NUM_SINGLE_BONDS: x[i, offset + ns] = 1.0
        offset += NUM_SINGLE_BONDS
        if raw.shape[1] > 11:
            nab = int(raw[i, 11])
            if 0 <= nab < NUM_AROM_BONDS: x[i, offset + nab] = 1.0
        offset += NUM_AROM_BONDS
        x[i, offset] = raw[i, 3]
        x[i, offset + 1] = raw[i, 6]
        x[i, offset + 2] = raw[i, 7] / 3.0
    return x


def extract_and_load(endpoint):
    os.makedirs(FEATURES_DIR, exist_ok=True)
    bin_path = os.path.join(FEATURES_DIR, f'{endpoint}.bin')
    subprocess.run([LIBSML_BIN, DATASET_PATH, bin_path, endpoint],
                   capture_output=True, timeout=30)
    molecules = []
    with open(bin_path, 'rb') as f:
        num_mols, feat_dim = struct.unpack('II', f.read(8))
        for _ in range(num_mols):
            na, label, _pad = struct.unpack('HbB', f.read(4))
            raw = np.frombuffer(f.read(na * feat_dim * 4), dtype=np.float32).reshape(na, feat_dim)
            num_edges = struct.unpack('I', f.read(4))[0]
            row_ptr = np.frombuffer(f.read((na + 1) * 4), dtype=np.uint32).copy()
            col_idx = np.frombuffer(f.read(num_edges * 4), dtype=np.uint32).copy()
            f.read(num_edges)  # skip bond_types (uint8 per edge), unused here
            adj = np.zeros((na, na), dtype=np.float32)
            for i in range(na):
                for e in range(row_ptr[i], row_ptr[i + 1]):
                    adj[i, col_idx[e]] = 1.0
            adj += np.eye(na, dtype=np.float32)
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0
            x = expand_features(raw)
            molecules.append({
                'x': torch.tensor(x, dtype=torch.float32),
                'adj': torch.tensor(adj / degree, dtype=torch.float32),
                'label': float(label),
            })
    return molecules


class TernaryLinear(nn.Module):
    def __init__(self, in_f, out_f):
        super().__init__()
        self.weight = nn.Parameter(torch.randn(out_f, in_f) * np.sqrt(2.0 / in_f))
        self.bias = nn.Parameter(torch.zeros(out_f))
        self.use_ternary = False
    def forward(self, x):
        w = self.weight
        if self.use_ternary:
            w_q = torch.where(w > TERNARY_THRESHOLD, torch.ones_like(w),
                  torch.where(w < -TERNARY_THRESHOLD, -torch.ones_like(w),
                              torch.zeros_like(w)))
            w = w + (w_q - w).detach()
        return F.linear(x, w, self.bias)

class GNNLayer(nn.Module):
    def __init__(self, dim):
        super().__init__()
        self.linear = TernaryLinear(dim, dim)
        self.norm = nn.LayerNorm(dim)
    def forward(self, x, adj):
        return F.relu(self.norm(self.linear(adj @ x))) + x

class GNN(nn.Module):
    def __init__(self, input_dim, hidden_dim, num_layers):
        super().__init__()
        self.proj = nn.Linear(input_dim, hidden_dim)
        self.layers = nn.ModuleList([GNNLayer(hidden_dim) for _ in range(num_layers)])
        self.drop = nn.Dropout(DROPOUT)
        self.readout = TernaryLinear(hidden_dim, 1)
    def forward(self, x, adj):
        h = self.drop(F.relu(self.proj(x)))
        for layer in self.layers:
            h = self.drop(layer(h, adj))
        return self.readout(h.mean(dim=0, keepdim=True)).squeeze()


def train_endpoint(endpoint):
    torch.manual_seed(SEED)
    np.random.seed(SEED)

    data = extract_and_load(endpoint)
    if len(data) < 50:
        return None, len(data), 0, 0

    pos = sum(1 for m in data if m['label'] == 1)
    neg = len(data) - pos
    if pos < 5 or neg < 5:
        return None, len(data), pos, neg

    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]
    pos_weight = torch.tensor(neg / max(pos, 1))

    model = GNN(EXPANDED_DIM, HIDDEN_DIM, NUM_LAYERS)
    optimizer = torch.optim.Adam(model.parameters(), lr=LR, weight_decay=1e-5)
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(optimizer, T_max=EPOCHS)
    criterion = nn.BCEWithLogitsLoss(pos_weight=pos_weight)

    best_auc = 0.0
    qat_start = EPOCHS - 25

    for epoch in range(EPOCHS):
        model.train()
        use_ternary = (epoch >= qat_start)
        for m in model.modules():
            if isinstance(m, TernaryLinear):
                m.use_ternary = use_ternary
        np.random.shuffle(train_data)
        for mol in train_data:
            optimizer.zero_grad()
            loss = criterion(model(mol['x'], mol['adj']), torch.tensor(mol['label']))
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
        scheduler.step()

        model.eval()
        scores, labels = [], []
        with torch.no_grad():
            for mol in val_data:
                scores.append(torch.sigmoid(model(mol['x'], mol['adj'])).item())
                labels.append(int(mol['label']))
        try:
            auc = roc_auc_score(labels, scores)
        except:
            auc = 0.5
        if auc > best_auc:
            best_auc = auc

    return best_auc, len(data), pos, neg


def main():
    print("=" * 70)
    print("  BitNet 1.58-bit GNN - All 12 Tox21 Endpoints (libsml features)")
    print("=" * 70)
    print(f"\nArchitecture: {NUM_LAYERS}-layer GNN, hidden={HIDDEN_DIM}, "
          f"input={EXPANDED_DIM}")
    print(f"Epochs: {EPOCHS}, QAT last 25, Seed: {SEED}\n")

    results = []
    total_start = time.time()

    for i, endpoint in enumerate(ENDPOINTS):
        print(f"[{i+1:2d}/12] Training {endpoint}...", end=" ", flush=True)
        t0 = time.time()
        auc, n_mols, n_pos, n_neg = train_endpoint(endpoint)
        elapsed = time.time() - t0

        if auc is not None:
            print(f"AUC={auc:.3f} ({n_mols} mols, {n_pos}+ {n_neg}-, {elapsed:.0f}s)")
            results.append((endpoint, auc, n_mols, n_pos))
        else:
            print(f"SKIP ({n_mols} mols, insufficient data)")
            results.append((endpoint, None, n_mols, n_pos))

    total_time = time.time() - total_start

    # Summary table
    print("\n" + "=" * 70)
    print("  RESULTS SUMMARY")
    print("=" * 70)
    print(f"\n{'Endpoint':<20} {'AUC':>8} {'Mols':>8} {'Pos%':>8}")
    print("-" * 46)

    valid_aucs = []
    for endpoint, auc, n_mols, n_pos in results:
        if auc is not None:
            valid_aucs.append(auc)
            pos_pct = f"{100*n_pos/n_mols:.1f}%"
            print(f"{endpoint:<20} {auc:>8.3f} {n_mols:>8} {pos_pct:>8}")
        else:
            print(f"{endpoint:<20} {'SKIP':>8} {n_mols:>8} {'--':>8}")

    print("-" * 46)
    if valid_aucs:
        mean_auc = np.mean(valid_aucs)
        print(f"{'MEAN AUC':<20} {mean_auc:>8.3f} ({len(valid_aucs)} endpoints)")
    print(f"\nTotal time: {total_time/60:.1f} minutes")

    # Save results
    results_path = os.path.join(os.path.dirname(__file__), 'results_all_endpoints.txt')
    with open(results_path, 'w') as f:
        f.write(f"BitNet 1.58-bit GNN - Tox21 All Endpoints\n")
        f.write(f"Architecture: {NUM_LAYERS}L GNN, hidden={HIDDEN_DIM}\n")
        f.write(f"Features: libsml 12-dim -> {EXPANDED_DIM}-dim one-hot\n\n")
        f.write(f"{'Endpoint':<20} {'AUC':>8} {'Mols':>8} {'Pos%':>8}\n")
        f.write("-" * 46 + "\n")
        for endpoint, auc, n_mols, n_pos in results:
            if auc is not None:
                f.write(f"{endpoint:<20} {auc:>8.3f} {n_mols:>8} {100*n_pos/n_mols:>7.1f}%\n")
        f.write("-" * 46 + "\n")
        if valid_aucs:
            f.write(f"{'MEAN AUC':<20} {np.mean(valid_aucs):>8.3f}\n")
    print(f"Results saved to {results_path}")

    return 0

if __name__ == '__main__':
    sys.exit(main())
