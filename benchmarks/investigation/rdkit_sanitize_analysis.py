#!/usr/bin/env python3
"""
Investigation: What does RDKit REALLY do with sanitize=True vs sanitize=False?

This script benchmarks RDKit's parsing with different sanitization levels
and profiles what operations are being performed.
"""

import time
import sys
from rdkit import Chem
from rdkit import RDLogger

# Suppress RDKit warnings for cleaner output
RDLogger.DisableLog('rdApp.*')

# Test molecules from Tox21 dataset
test_smiles = [
    "CCO",                                      # Simple
    "c1ccccc1",                                 # Aromatic
    "C1CCCCC1",                                 # Ring
    "CC(C)Cc1ccc(cc1)C(C)C(=O)O",              # Ibuprofen
    "CC(=O)Oc1ccccc1C(=O)O",                   # Aspirin
    "CN1C=NC2=C1C(=O)N(C(=O)N2C)C",            # Caffeine
]

def benchmark_rdkit(smiles_list, sanitize, num_iterations=1000):
    """Benchmark RDKit parsing with specified sanitization"""
    start = time.perf_counter()

    success = 0
    for _ in range(num_iterations):
        for smiles in smiles_list:
            mol = Chem.MolFromSmiles(smiles, sanitize=sanitize)
            if mol is not None:
                success += 1

    end = time.perf_counter()
    elapsed = (end - start) * 1000  # Convert to ms

    total_mols = len(smiles_list) * num_iterations
    throughput = (total_mols / elapsed) * 1000  # mols/sec
    latency = (elapsed * 1000) / total_mols  # us/mol

    return {
        'elapsed_ms': elapsed,
        'throughput': throughput,
        'latency_us': latency,
        'success': success,
        'total': total_mols
    }

def inspect_mol_operations(smiles, sanitize):
    """Inspect what operations are performed on a molecule"""
    print(f"\n{'='*60}")
    print(f"SMILES: {smiles}")
    print(f"Sanitize: {sanitize}")
    print(f"{'='*60}")

    mol = Chem.MolFromSmiles(smiles, sanitize=sanitize)

    if mol is None:
        print("❌ Parsing failed")
        return

    print(f"✓ Parsing successful")
    print(f"  Atoms: {mol.GetNumAtoms()}")
    print(f"  Bonds: {mol.GetNumBonds()}")
    print(f"  Rings: {Chem.GetSSSR(mol)}")

    if sanitize:
        print(f"\n  Aromatic atoms: {sum(1 for a in mol.GetAtoms() if a.GetIsAromatic())}")
        print(f"  Aromatic bonds: {sum(1 for b in mol.GetBonds() if b.GetIsAromatic())}")

        # Check if valence was validated
        for atom in mol.GetAtoms():
            try:
                valence = atom.GetTotalValence()
                implicit_h = atom.GetTotalNumHs()
                print(f"  Atom {atom.GetSymbol()}: valence={valence}, implicit_H={implicit_h}")
            except:
                print(f"  Atom {atom.GetSymbol()}: valence check failed")

def main():
    print("="*70)
    print("RDKit Sanitization Analysis")
    print("="*70)

    # Benchmark 1: With sanitization (default)
    print("\n[1] Benchmarking RDKit WITH sanitization...")
    results_sanitize = benchmark_rdkit(test_smiles, sanitize=True, num_iterations=1000)

    print(f"  Throughput: {results_sanitize['throughput']:,.0f} mol/s")
    print(f"  Latency: {results_sanitize['latency_us']:.2f} μs/mol")
    print(f"  Total time: {results_sanitize['elapsed_ms']:.2f} ms")
    print(f"  Success rate: {results_sanitize['success']}/{results_sanitize['total']} ({100*results_sanitize['success']/results_sanitize['total']:.1f}%)")

    # Benchmark 2: Without sanitization
    print("\n[2] Benchmarking RDKit WITHOUT sanitization...")
    results_no_sanitize = benchmark_rdkit(test_smiles, sanitize=False, num_iterations=1000)

    print(f"  Throughput: {results_no_sanitize['throughput']:,.0f} mol/s")
    print(f"  Latency: {results_no_sanitize['latency_us']:.2f} μs/mol")
    print(f"  Total time: {results_no_sanitize['elapsed_ms']:.2f} ms")
    print(f"  Success rate: {results_no_sanitize['success']}/{results_no_sanitize['total']} ({100*results_no_sanitize['success']/results_no_sanitize['total']:.1f}%)")

    # Calculate speedup
    speedup = results_no_sanitize['throughput'] / results_sanitize['throughput']
    print(f"\n[3] Speedup (no sanitize vs sanitize): {speedup:.2f}×")

    # Detailed inspection
    print("\n" + "="*70)
    print("Detailed Inspection of Operations")
    print("="*70)

    for smiles in ["c1ccccc1", "CC(=O)O"]:  # Benzene and acetic acid
        inspect_mol_operations(smiles, sanitize=False)
        inspect_mol_operations(smiles, sanitize=True)

    # Write summary
    print("\n" + "="*70)
    print("SUMMARY")
    print("="*70)
    print(f"RDKit WITH sanitization:    {results_sanitize['throughput']:>10,.0f} mol/s")
    print(f"RDKit WITHOUT sanitization: {results_no_sanitize['throughput']:>10,.0f} mol/s")
    print(f"Speedup factor:             {speedup:>10.2f}×")
    print(f"\nSanitization overhead: {100*(1 - 1/speedup):.1f}% slower")

if __name__ == "__main__":
    main()
