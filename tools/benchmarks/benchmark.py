#!/usr/bin/env python3
"""
Benchmark: libsml vs RDKit

Compara a performance de parsing entre libsml e RDKit.
"""

import time
from rdkit import Chem

# Moléculas de teste
SMILES_DATASET = [
    "CCO",
    "c1ccccc1",
    "CC(C)C",
    "CC(=O)Oc1ccccc1C(=O)O",  # Aspirina
]

def benchmark_rdkit():
    """Benchmark do RDKit"""
    start = time.perf_counter()
    for smi in SMILES_DATASET:
        mol = Chem.MolFromSmiles(smi)
    elapsed = time.perf_counter() - start
    return elapsed

def benchmark_libsml():
    """TODO: Benchmark da libsml via ctypes"""
    pass

if __name__ == "__main__":
    print("=== SMILES Parser Benchmark ===\n")
    
    rdkit_time = benchmark_rdkit()
    print(f"RDKit: {rdkit_time*1000:.2f}ms")
    
    # TODO: Adicionar libsml quando estiver pronta
    print("\nlibsml: (em desenvolvimento)")
