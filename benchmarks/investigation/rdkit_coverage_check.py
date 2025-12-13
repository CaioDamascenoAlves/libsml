#!/usr/bin/env python3
"""
Check RDKit coverage on Tox21 dataset
"""
from rdkit import Chem
import time

dataset_path = "benchmarks/datasets/tox21_smiles.csv"

total = 0
passed_nosanit = 0
passed_sanit = 0

with open(dataset_path, 'r') as f:
    # Skip header
    next(f)

    for line in f:
        line = line.strip()
        if not line:
            continue

        total += 1

        # Extract SMILES (last column)
        smiles = line.split(',')[-1]

        # Test WITHOUT sanitization
        mol_nosanit = Chem.MolFromSmiles(smiles, sanitize=False)
        if mol_nosanit:
            passed_nosanit += 1

        # Test WITH sanitization
        mol_sanit = Chem.MolFromSmiles(smiles, sanitize=True)
        if mol_sanit:
            passed_sanit += 1

print(f"Total molecules: {total}")
print(f"\nRDKit WITHOUT sanitization:")
print(f"  Passed: {passed_nosanit} ({100*passed_nosanit/total:.1f}%)")
print(f"  Failed: {total - passed_nosanit} ({100*(total-passed_nosanit)/total:.1f}%)")

print(f"\nRDKit WITH sanitization:")
print(f"  Passed: {passed_sanit} ({100*passed_sanit/total:.1f}%)")
print(f"  Failed: {total - passed_sanit} ({100*(total-passed_sanit)/total:.1f}%)")

print(f"\nDifference:")
print(f"  Sanitization rejects {passed_nosanit - passed_sanit} additional molecules")
