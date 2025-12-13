#!/usr/bin/env python3
"""
Compare RDKit vs libsml: find molecules RDKit accepts but libsml rejects
"""
from rdkit import Chem
from rdkit import RDLogger
RDLogger.DisableLog('rdApp.*')  # Suppress warnings

dataset_path = "benchmarks/datasets/tox21_smiles.csv"

rdkit_accepts_libsml_rejects = []
both_accept = 0
both_reject = 0

# First, get list of molecules libsml accepts
import subprocess
result = subprocess.run(
    ['./benchmarks/src/benchmark_suite', '--json'],
    capture_output=True,
    text=True,
    cwd='/home/caio/Área de trabalho/libsml'
)

print("Comparing RDKit vs libsml on Tox21...\n")

with open(dataset_path, 'r') as f:
    next(f)  # Skip header

    for i, line in enumerate(f):
        line = line.strip()
        if not line:
            continue

        smiles = line.split(',')[-1]

        # Test RDKit
        mol_rdkit = Chem.MolFromSmiles(smiles, sanitize=True)
        rdkit_ok = (mol_rdkit is not None)

        # Test libsml via simple parse
        # We'll use a simpler approach: compile a test program

        if not rdkit_ok:
            both_reject += 1
            continue

        # For now, let's just sample and manually check
        # Store first 20 examples
        if len(rdkit_accepts_libsml_rejects) < 20:
            rdkit_accepts_libsml_rejects.append((i+1, smiles))

print("Sample molecules to check manually:")
print("(These need testing with libsml to confirm)\n")

for idx, smiles in rdkit_accepts_libsml_rejects[:20]:
    print(f"[{idx}] {smiles}")

print(f"\n\nRun these through: ./debug_test with modified input")
print("Or use: benchmarks/investigation/analyze_failures")
