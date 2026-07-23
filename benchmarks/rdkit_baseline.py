#!/usr/bin/env python3
"""Canonical RDKit parsing baseline for libsml comparison.

Measures Chem.MolFromSmiles throughput (sanitize=False / sanitize=True)
on the Tox21 dataset. RDKit is used ONLY as an external reference baseline,
never in the libsml pipeline.

Usage: python3 rdkit_baseline.py
"""
import csv
import statistics
import time
import rdkit
from rdkit import Chem, RDLogger

RDLogger.DisableLog("rdApp.*")

DATASET = "datasets/tox21/tox21.csv"
RUNS = 3


def load_smiles(path):
    smiles = []
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        col = "smiles" if "smiles" in reader.fieldnames else "SMILES"
        for row in reader:
            s = row.get(col)
            if s:
                smiles.append(s)
    return smiles


def bench(smiles, sanitize):
    # warm-up
    for s in smiles[:100]:
        Chem.MolFromSmiles(s, sanitize=sanitize)
    rates = []
    for _ in range(RUNS):
        t0 = time.perf_counter()
        for s in smiles:
            Chem.MolFromSmiles(s, sanitize=sanitize)
        dt = time.perf_counter() - t0
        rates.append(len(smiles) / dt)
    return statistics.median(rates), rates


def main():
    smiles = load_smiles(DATASET)
    print(f"RDKit {rdkit.__version__} | dataset {DATASET} | n={len(smiles)}")
    for sanitize in (False, True):
        med, rates = bench(smiles, sanitize)
        print(f"sanitize={sanitize}: median={med:,.0f} mol/s  runs={[round(r) for r in rates]}")


if __name__ == "__main__":
    main()
