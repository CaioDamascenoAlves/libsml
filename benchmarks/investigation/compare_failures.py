#!/usr/bin/env python3
"""
Find molecules that RDKit accepts but libsml rejects
"""
from rdkit import Chem
import subprocess
import sys

dataset_path = "benchmarks/datasets/tox21_smiles.csv"

print("Finding molecules RDKit accepts but libsml rejects...\n")

failures = []

with open(dataset_path, 'r') as f:
    next(f)  # Skip header

    for line in f:
        line = line.strip()
        if not line:
            continue

        smiles = line.split(',')[-1]

        # Check RDKit (with sanitization)
        mol_rdkit = Chem.MolFromSmiles(smiles, sanitize=True)
        if not mol_rdkit:
            continue  # RDKit also rejects, skip

        # Check libsml (with valence validation)
        result = subprocess.run(
            ['./benchmarks/investigation/analyze_failures'],
            input=smiles.encode(),
            capture_output=True,
            timeout=1
        )

        # If libsml rejects but RDKit accepts
        if result.returncode != 0 or b'FAIL' in result.stdout:
            failures.append(smiles)

            if len(failures) <= 20:
                print(f"[{len(failures)}] {smiles}")

        if len(failures) >= 100:
            break

print(f"\n\nTotal found: {len(failures)}")
print("\nThese are valid molecules (RDKit says OK) that libsml rejects.")
print("This suggests libsml validation is too strict.")
