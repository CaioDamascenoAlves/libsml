#!/usr/bin/env python3
"""
GIN + bond features (BitNet 1.58-bit) on Tox21 NR-AhR.

Isolated A/B test against the GCN baseline (AUC 0.882).
Same seed, split, hparams, feature expansion, QAT schedule.
Differences vs train_all_endpoints.py:
  - Reads bond_types from .bin (uint8 per directed edge)
  - GINLayer with learnable epsilon and edge embedding
  - Sum aggregation (no degree normalization)

Usage: python3 train_nr_ahr_gin.py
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
ENDPOINT = 'NR-AhR'

HIDDEN_DIM = 64
NUM_LAYERS = 3
EPOCHS = 80
LR = 0.001
SEED = 42
TRAIN_SPLIT = 0.8
DROPOUT = 0.2
TERNARY_THRESHOLD = 0.3
NUM_BOND_TYPES = 4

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
    bin_path = os.path.join(FEATURES_DIR, f'{ENDPOINT}.bin')
    if not os.path.exists(bin_path):
        subprocess.run([LIBSML_BIN, DATASET_PATH, bin_path, ENDPOINT],
                       capture_output=True, timeout=60)
    molecules = []
    with open(bin_path, 'rb') as f:
        num_mols, feat_dim = struct.unpack('II', f.read(8))
        for _ in range(num_mols):
            na, label, _pad = struct.unpack('HbB', f.read(4))
            raw = np.frombuffer(f.read(na * feat_dim * 4),
                                dtype=np.float32).reshape(na, feat_dim)
            num_edges = struct.unpack('I', f.read(4))[0]
            row_ptr = np.frombuffer(f.read((na + 1) * 4), dtype=np.uint32)
            col_idx = np.frombuffer(f.read(num_edges * 4), dtype=np.uint32)
            bond_types = np.frombuffer(f.read(num_edges), dtype=np.uint8)

            src = np.empty(num_edges, dtype=np.int64)
            for i in range(na):
                src[row_ptr[i]:row_ptr[i + 1]] = i
            dst = col_idx.astype(np.int64)

            x = expand_features(raw)
            molecules.append({
                'x': torch.tensor(x, dtype=torch.float32),
                'src': torch.tensor(src, dtype=torch.long),
                'dst': torch.tensor(dst, dtype=torch.long),
                'bonds': torch.tensor(bond_types.astype(np.int64), dtype=torch.long),
                'na': int(na),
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


class GINLayer(nn.Module):
    def __init__(self, dim):
        super().__init__()
        self.eps = nn.Parameter(torch.zeros(1))
        self.edge_emb = nn.Embedding(NUM_BOND_TYPES, dim)
        self.lin1 = TernaryLinear(dim, dim)
        self.lin2 = TernaryLinear(dim, dim)
        self.norm = nn.LayerNorm(dim)

    def forward(self, h, src, dst, bonds, na):
        # message_j = h[src_j] + edge_emb[bond_j]
        msg = h[src] + self.edge_emb(bonds)
        agg = torch.zeros_like(h)
        agg.index_add_(0, dst, msg)
        out = (1.0 + self.eps) * h + agg
        out = self.lin2(F.relu(self.norm(self.lin1(out))))
        return F.relu(out) + h  # residual


class GIN(nn.Module):
    def __init__(self, input_dim, hidden_dim, num_layers):
        super().__init__()
        self.proj = nn.Linear(input_dim, hidden_dim)
        self.layers = nn.ModuleList([GINLayer(hidden_dim) for _ in range(num_layers)])
        self.drop = nn.Dropout(DROPOUT)
        self.readout = TernaryLinear(hidden_dim, 1)

    def forward(self, mol):
        h = self.drop(F.relu(self.proj(mol['x'])))
        for layer in self.layers:
            h = self.drop(layer(h, mol['src'], mol['dst'], mol['bonds'], mol['na']))
        return self.readout(h.mean(dim=0, keepdim=True)).squeeze()


def main():
    print("=" * 70)
    print(f"  GIN + bond features (BitNet 1.58-bit) - {ENDPOINT}")
    print("=" * 70)

    torch.manual_seed(SEED)
    np.random.seed(SEED)

    print(f"\nLoading {ENDPOINT}...")
    data = extract_and_load()
    pos = sum(1 for m in data if m['label'] == 1)
    neg = len(data) - pos
    print(f"  {len(data)} mols ({pos}+ {neg}-)")

    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]
    pos_weight = torch.tensor(neg / max(pos, 1))

    model = GIN(EXPANDED_DIM, HIDDEN_DIM, NUM_LAYERS)
    n_params = sum(p.numel() for p in model.parameters())
    print(f"  Model: {NUM_LAYERS}L GIN, hidden={HIDDEN_DIM}, "
          f"input={EXPANDED_DIM}, params={n_params}")

    optimizer = torch.optim.Adam(model.parameters(), lr=LR, weight_decay=1e-5)
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(optimizer, T_max=EPOCHS)
    criterion = nn.BCEWithLogitsLoss(pos_weight=pos_weight)

    best_auc = 0.0
    qat_start = EPOCHS - 25
    t0 = time.time()

    for epoch in range(EPOCHS):
        model.train()
        use_ternary = (epoch >= qat_start)
        for m in model.modules():
            if isinstance(m, TernaryLinear):
                m.use_ternary = use_ternary
        np.random.shuffle(train_data)
        for mol in train_data:
            optimizer.zero_grad()
            loss = criterion(model(mol), torch.tensor(mol['label']))
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
        scheduler.step()

        model.eval()
        scores, labels = [], []
        with torch.no_grad():
            for mol in val_data:
                scores.append(torch.sigmoid(model(mol)).item())
                labels.append(int(mol['label']))
        try:
            auc = roc_auc_score(labels, scores)
        except Exception:
            auc = 0.5
        if auc > best_auc:
            best_auc = auc
        tag = " [QAT]" if use_ternary else ""
        print(f"  epoch {epoch+1:3d}/{EPOCHS}  AUC={auc:.4f}  best={best_auc:.4f}{tag}")

    elapsed = time.time() - t0
    print("\n" + "=" * 70)
    print(f"  BEST AUC: {best_auc:.4f}  (baseline GCN: 0.882, delta: {best_auc-0.882:+.4f})")
    print(f"  Time: {elapsed:.0f}s")
    print("=" * 70)


if __name__ == '__main__':
    main()
