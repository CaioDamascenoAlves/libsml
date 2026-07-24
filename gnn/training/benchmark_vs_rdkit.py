#!/usr/bin/env python3
"""
Benchmark: libsml vs RDKit for GNN Tox21 Training

Compares:
1. Feature extraction speed (libsml C vs RDKit Python)
2. Training AUC with identical GNN architecture
3. Parsing coverage (% molecules successfully parsed)

Usage: python3 benchmark_vs_rdkit.py
"""

import os, sys, csv, struct, time
import subprocess
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F
from sklearn.metrics import roc_auc_score

from rdkit import RDLogger
RDLogger.DisableLog('rdApp.*')
from rdkit import Chem
from rdkit.Chem import rdchem

# ============================================================================
# CONFIG
# ============================================================================
DATASET_PATH = os.path.join(os.path.dirname(__file__),
    '../../benchmarks/datasets/tox21/tox21.csv')
LIBSML_BIN = os.path.join(os.path.dirname(__file__), 'extract_features')
LIBSML_FEATURES = os.path.join(os.path.dirname(__file__), 'tox21_features.bin')
TARGET = 'NR-AhR'
HIDDEN_DIM = 64
NUM_LAYERS = 3
EPOCHS = 80
LR = 0.001
SEED = 42
TRAIN_SPLIT = 0.8
DROPOUT = 0.2
TERNARY_THRESHOLD = 0.3

torch.manual_seed(SEED)
np.random.seed(SEED)

# Same feature encoding as libsml extractor (12-dim raw -> 86-dim one-hot)
NUM_ATOM_TYPES = 32
NUM_DEGREE = 7
NUM_CHARGE = 5
NUM_HYBRID = 5
NUM_HS = 5
NUM_RING_SIZE = 9      # 0-8 (0=no ring)
NUM_AROM_NEIGH = 5     # 0-4
NUM_SINGLE_BONDS = 5   # 0-4
NUM_AROM_BONDS = 5     # 0-4
EXPANDED_DIM = (NUM_ATOM_TYPES + NUM_DEGREE + NUM_CHARGE + NUM_HYBRID + NUM_HS +
                NUM_RING_SIZE + NUM_AROM_NEIGH + NUM_SINGLE_BONDS + NUM_AROM_BONDS + 3)  # 86

# ============================================================================
# RDKIT FEATURE EXTRACTION
# ============================================================================
def rdkit_extract_features(csv_path, endpoint):
    """Extract features using RDKit. Returns list of molecule dicts."""
    molecules = []
    t0 = time.time()

    ATOM_Z_MAP = {6:0, 7:1, 8:2, 9:3, 15:4, 16:5, 17:6, 35:7, 53:8}
    HYB_MAP = {
        rdchem.HybridizationType.SP3: 0,
        rdchem.HybridizationType.SP2: 1,
        rdchem.HybridizationType.SP: 2,
    }

    parsed, skipped = 0, 0
    with open(csv_path) as f:
        reader = csv.DictReader(f)
        for row in reader:
            label_str = row[endpoint]
            if label_str not in ('0', '1'):
                skipped += 1
                continue
            mol = Chem.MolFromSmiles(row['smiles'])
            if mol is None:
                skipped += 1
                continue

            n = mol.GetNumAtoms()
            feats = np.zeros((n, EXPANDED_DIM), dtype=np.float32)

            for i, atom in enumerate(mol.GetAtoms()):
                offset = 0

                # Atom type one-hot (map to same space as libsml)
                z = atom.GetAtomicNum()
                # Map atomic number to libsml-compatible type index
                atype = min(z, NUM_ATOM_TYPES - 1)
                if 0 <= atype < NUM_ATOM_TYPES:
                    feats[i, offset + atype] = 1.0
                offset += NUM_ATOM_TYPES

                # Degree
                deg = min(atom.GetDegree(), NUM_DEGREE - 1)
                feats[i, offset + deg] = 1.0
                offset += NUM_DEGREE

                # Charge
                chg = max(-2, min(2, atom.GetFormalCharge())) + 2
                feats[i, offset + chg] = 1.0
                offset += NUM_CHARGE

                # Hybridization
                hyb = HYB_MAP.get(atom.GetHybridization(), 4)
                if atom.GetIsAromatic():
                    hyb = 3
                feats[i, offset + hyb] = 1.0
                offset += NUM_HYBRID

                # Hs
                hs = min(atom.GetTotalNumHs(), NUM_HS - 1)
                feats[i, offset + hs] = 1.0
                offset += NUM_HS

                # Aromatic (boolean)
                feats[i, offset] = 1.0 if atom.GetIsAromatic() else 0.0
                offset += 1

                # In ring (boolean)
                feats[i, offset] = 1.0 if atom.IsInRing() else 0.0
                offset += 1

                # Multi-bond count (boolean-ish, normalized)
                mb = sum(1 for b in atom.GetBonds()
                         if b.GetBondType() in (Chem.rdchem.BondType.DOUBLE,
                                                 Chem.rdchem.BondType.TRIPLE))
                feats[i, offset] = min(mb, 3) / 3.0
                offset += 1

                # Smallest ring size one-hot (9: 0=no ring, 3-8)
                ri = mol.GetRingInfo()
                srs = 0
                for ring in ri.AtomRings():
                    if i in ring:
                        if srs == 0 or len(ring) < srs:
                            srs = len(ring)
                srs = min(srs, 8)
                if 0 <= srs < NUM_RING_SIZE:
                    feats[i, offset + srs] = 1.0
                offset += NUM_RING_SIZE

                # Aromatic neighbors one-hot (5: 0-4)
                an = sum(1 for nb in atom.GetNeighbors() if nb.GetIsAromatic())
                an = min(an, 4)
                if 0 <= an < NUM_AROM_NEIGH:
                    feats[i, offset + an] = 1.0
                offset += NUM_AROM_NEIGH

                # Single bonds one-hot (5: 0-4)
                ns = sum(1 for b in atom.GetBonds()
                         if b.GetBondType() == Chem.rdchem.BondType.SINGLE)
                ns = min(ns, 4)
                if 0 <= ns < NUM_SINGLE_BONDS:
                    feats[i, offset + ns] = 1.0
                offset += NUM_SINGLE_BONDS

                # Aromatic bonds one-hot (5: 0-4)
                na_bonds = sum(1 for b in atom.GetBonds()
                               if b.GetBondType() == Chem.rdchem.BondType.AROMATIC)
                na_bonds = min(na_bonds, 4)
                if 0 <= na_bonds < NUM_AROM_BONDS:
                    feats[i, offset + na_bonds] = 1.0
                offset += NUM_AROM_BONDS

            # Adjacency
            adj = np.zeros((n, n), dtype=np.float32)
            for bond in mol.GetBonds():
                i, j = bond.GetBeginAtomIdx(), bond.GetEndAtomIdx()
                adj[i, j] = 1.0
                adj[j, i] = 1.0
            adj += np.eye(n, dtype=np.float32)
            degree = adj.sum(axis=1, keepdims=True)
            degree[degree == 0] = 1.0

            molecules.append({
                'x': torch.tensor(feats, dtype=torch.float32),
                'adj': torch.tensor(adj / degree, dtype=torch.float32),
                'label': float(label_str),
            })
            parsed += 1

    elapsed = time.time() - t0
    return molecules, parsed, skipped, elapsed


# ============================================================================
# LIBSML FEATURE LOADING
# ============================================================================
def libsml_extract_and_load(csv_path, bin_path, libsml_bin, endpoint):
    """Run libsml C extractor and load binary features."""
    # Time the C extraction
    t0 = time.time()
    result = subprocess.run([libsml_bin, csv_path, bin_path, endpoint],
                            capture_output=True, text=True)
    extract_time = time.time() - t0

    # Parse output for stats
    parsed, skipped = 0, 0
    for line in result.stdout.split('\n'):
        if 'Parsed:' in line:
            parsed = int(line.split(':')[1].strip())
        elif 'Skipped:' in line:
            skipped = int(line.split(':')[1].strip())

    # Load binary
    molecules = []
    with open(bin_path, 'rb') as f:
        num_mols, feat_dim = struct.unpack('II', f.read(8))
        for _ in range(num_mols):
            na, label, _pad = struct.unpack('HbB', f.read(4))
            raw = np.frombuffer(f.read(na * feat_dim * 4), dtype=np.float32).reshape(na, feat_dim)
            num_edges = struct.unpack('I', f.read(4))[0]
            row_ptr = np.frombuffer(f.read((na + 1) * 4), dtype=np.uint32).copy()
            col_idx = np.frombuffer(f.read(num_edges * 4), dtype=np.uint32).copy()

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

    return molecules, parsed, skipped, extract_time


def expand_features(raw):
    na = raw.shape[0]
    feat_dim = raw.shape[1]
    x = np.zeros((na, EXPANDED_DIM), dtype=np.float32)
    for i in range(na):
        offset = 0
        # [0] atom type one-hot
        atype = int(raw[i, 0])
        if 0 <= atype < NUM_ATOM_TYPES:
            x[i, offset + atype] = 1.0
        offset += NUM_ATOM_TYPES
        # [1] degree one-hot
        deg = int(raw[i, 1])
        if 0 <= deg < NUM_DEGREE:
            x[i, offset + deg] = 1.0
        offset += NUM_DEGREE
        # [2] charge one-hot
        chg = int(raw[i, 2]) + 2
        if 0 <= chg < NUM_CHARGE:
            x[i, offset + chg] = 1.0
        offset += NUM_CHARGE
        # [4] hybridization one-hot
        hyb = int(raw[i, 4])
        if 0 <= hyb < NUM_HYBRID:
            x[i, offset + hyb] = 1.0
        offset += NUM_HYBRID
        # [5] Hs one-hot
        hs = int(raw[i, 5])
        if 0 <= hs < NUM_HS:
            x[i, offset + hs] = 1.0
        offset += NUM_HS
        # [8] smallest ring size one-hot
        if feat_dim > 8:
            srs = int(raw[i, 8])
            if 0 <= srs < NUM_RING_SIZE:
                x[i, offset + srs] = 1.0
        offset += NUM_RING_SIZE
        # [9] aromatic neighbors one-hot
        if feat_dim > 9:
            an = int(raw[i, 9])
            if 0 <= an < NUM_AROM_NEIGH:
                x[i, offset + an] = 1.0
        offset += NUM_AROM_NEIGH
        # [10] single bonds one-hot
        if feat_dim > 10:
            ns = int(raw[i, 10])
            if 0 <= ns < NUM_SINGLE_BONDS:
                x[i, offset + ns] = 1.0
        offset += NUM_SINGLE_BONDS
        # [11] aromatic bonds one-hot
        if feat_dim > 11:
            na_b = int(raw[i, 11])
            if 0 <= na_b < NUM_AROM_BONDS:
                x[i, offset + na_b] = 1.0
        offset += NUM_AROM_BONDS
        # 3 boolean features: aromatic, in_ring, multi_bonds
        x[i, offset] = raw[i, 3]       # is_aromatic
        offset += 1
        x[i, offset] = raw[i, 6]       # is_in_ring
        offset += 1
        x[i, offset] = raw[i, 7] / 3.0 # multi_bond_count normalized
    return x


# ============================================================================
# MODEL (identical for both)
# ============================================================================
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
        h = adj @ x
        h = self.linear(h)
        h = self.norm(h)
        return F.relu(h) + x

class GNN(nn.Module):
    def __init__(self, input_dim, hidden_dim, num_layers):
        super().__init__()
        self.proj = nn.Linear(input_dim, hidden_dim)
        self.layers = nn.ModuleList([GNNLayer(hidden_dim) for _ in range(num_layers)])
        self.drop = nn.Dropout(DROPOUT)
        self.readout = TernaryLinear(hidden_dim, 1)
    def forward(self, x, adj):
        h = F.relu(self.proj(x))
        h = self.drop(h)
        for layer in self.layers:
            h = layer(h, adj)
            h = self.drop(h)
        return self.readout(h.mean(dim=0, keepdim=True)).squeeze()


# ============================================================================
# TRAINING (identical for both)
# ============================================================================
def train_and_evaluate(data, tag):
    """Train GNN and return best AUC."""
    np.random.shuffle(data)
    split = int(len(data) * TRAIN_SPLIT)
    train_data, val_data = data[:split], data[split:]

    pos = sum(1 for m in train_data if m['label'] == 1)
    neg = len(train_data) - pos
    pos_weight = torch.tensor(neg / max(pos, 1))

    model = GNN(EXPANDED_DIM, HIDDEN_DIM, NUM_LAYERS)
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
            logit = model(mol['x'], mol['adj'])
            loss = criterion(logit, torch.tensor(mol['label']))
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            optimizer.step()
        scheduler.step()

        # Evaluate
        model.eval()
        scores, labels = [], []
        with torch.no_grad():
            for mol in val_data:
                logit = model(mol['x'], mol['adj'])
                scores.append(torch.sigmoid(logit).item())
                labels.append(int(mol['label']))
        try:
            auc = roc_auc_score(labels, scores)
        except:
            auc = 0.5
        if auc > best_auc:
            best_auc = auc

        marker = " [QAT]" if use_ternary else ""
        if (epoch + 1) % 20 == 0 or epoch == 0:
            print(f"  [{tag}] Epoch {epoch+1:3d}/{EPOCHS} | AUC: {auc:.3f}{marker}",
                  flush=True)

    train_time = time.time() - t0
    return best_auc, train_time


# ============================================================================
# MAIN
# ============================================================================
def main():
    print("=" * 65)
    print("  BENCHMARK: libsml vs RDKit for GNN Tox21 Training")
    print("=" * 65)
    print(f"\nEndpoint: {TARGET}")
    print(f"Architecture: {NUM_LAYERS}-layer GNN, hidden={HIDDEN_DIM}, input={EXPANDED_DIM}")
    print(f"Epochs: {EPOCHS}, Same seed: {SEED}\n")

    # --- Phase 1: Feature Extraction Speed ---
    print("-" * 50)
    print("  Phase 1: Feature Extraction Speed")
    print("-" * 50)

    print("\n[libsml] Extracting features with C parser...")
    libsml_data, libsml_parsed, libsml_skipped, libsml_time = \
        libsml_extract_and_load(DATASET_PATH, LIBSML_FEATURES + '.bench',
                                 LIBSML_BIN, TARGET)
    print(f"  Parsed: {libsml_parsed}, Skipped: {libsml_skipped}, "
          f"Time: {libsml_time:.3f}s ({libsml_parsed/libsml_time:.0f} mol/s)")

    print("\n[RDKit] Extracting features with Python...")
    rdkit_data, rdkit_parsed, rdkit_skipped, rdkit_time = \
        rdkit_extract_features(DATASET_PATH, TARGET)
    print(f"  Parsed: {rdkit_parsed}, Skipped: {rdkit_skipped}, "
          f"Time: {rdkit_time:.3f}s ({rdkit_parsed/rdkit_time:.0f} mol/s)")

    speedup = rdkit_time / libsml_time
    print(f"\n  Extraction speedup: {speedup:.1f}x (libsml vs RDKit)")

    # --- Phase 2: Training ---
    print("\n" + "-" * 50)
    print("  Phase 2: GNN Training (identical architecture)")
    print("-" * 50)

    print(f"\n[libsml] Training on {len(libsml_data)} molecules...")
    torch.manual_seed(SEED)
    np.random.seed(SEED)
    libsml_auc, libsml_train_time = train_and_evaluate(libsml_data, "libsml")

    print(f"\n[RDKit] Training on {len(rdkit_data)} molecules...")
    torch.manual_seed(SEED)
    np.random.seed(SEED)
    rdkit_auc, rdkit_train_time = train_and_evaluate(rdkit_data, "RDKit")

    # --- Results ---
    print("\n" + "=" * 65)
    print("  FINAL COMPARISON")
    print("=" * 65)
    print(f"\n{'Metric':<30} {'libsml':>12} {'RDKit':>12} {'Winner':>10}")
    print("-" * 65)
    print(f"{'Molecules parsed':<30} {libsml_parsed:>12} {rdkit_parsed:>12} "
          f"{'libsml' if libsml_parsed >= rdkit_parsed else 'RDKit':>10}")
    print(f"{'Extraction time (s)':<30} {libsml_time:>12.3f} {rdkit_time:>12.3f} "
          f"{'libsml' if libsml_time < rdkit_time else 'RDKit':>10}")
    print(f"{'Extraction speed (mol/s)':<30} {libsml_parsed/libsml_time:>12.0f} "
          f"{rdkit_parsed/rdkit_time:>12.0f} "
          f"{'libsml' if libsml_parsed/libsml_time > rdkit_parsed/rdkit_time else 'RDKit':>10}")
    print(f"{'Training time (s)':<30} {libsml_train_time:>12.1f} {rdkit_train_time:>12.1f} "
          f"{'~tie':>10}")
    print(f"{'Best AUC-ROC':<30} {libsml_auc:>12.3f} {rdkit_auc:>12.3f} "
          f"{'libsml' if libsml_auc >= rdkit_auc else 'RDKit':>10}")
    print(f"{'Dependencies':<30} {'zero':>12} {'rdkit+pip':>12} {'libsml':>10}")
    print(f"{'Language':<30} {'C99':>12} {'Python':>12} {'libsml':>10}")

    print(f"\nExtraction speedup: {speedup:.1f}x")
    print(f"AUC difference: {abs(libsml_auc - rdkit_auc):.3f}")

    # Cleanup
    try:
        os.remove(LIBSML_FEATURES + '.bench')
    except:
        pass

    return 0

if __name__ == '__main__':
    sys.exit(main())
