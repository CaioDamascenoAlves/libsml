#!/usr/bin/env python3
"""
coverage_test.py

Measures and compares the parsing coverage of libsml and RDKit on a given
ChEMBL dataset. This script provides a clear, quantitative measure of how many
molecules each library can successfully process from a large dataset.
"""

import argparse
import subprocess
import time
from pathlib import Path
import pandas as pd
from rdkit import Chem
from rdkit import RDLogger
import os
import multiprocessing

# Suppress RDKit's verbose error messages
RDLogger.DisableLog('rdApp.*')

LIBSML_DIR = Path(__file__).parent.parent.parent.resolve()
BINARY_DIR = LIBSML_DIR / 'benchmarks' / 'build'
BINARY_PATH = BINARY_DIR / 'benchmark_stdin_batch'
DEFAULT_DATASET = LIBSML_DIR / 'benchmarks' / 'datasets' / 'chembl' / 'chembl_small_10k.csv'

def compile_libsml_binary():
    """Compiles the C benchmark tool that reads from stdin."""
    print("─" * 80)
    print(f"Compiling libsml benchmark tool...")
    start_time = time.time()
    
    BINARY_DIR.mkdir(parents=True, exist_ok=True)
    
    compile_command = [
        'gcc',
        '-std=c99',
        '-O3',
        '-march=native',
        '-DNDEBUG',
        '-flto',
        '-o', str(BINARY_PATH),
        str(LIBSML_DIR / 'benchmarks' / 'src' / 'benchmark_stdin_batch.c'),
        '-I', str(LIBSML_DIR / 'include'),
        '-lm'
    ]

    try:
        subprocess.run(compile_command, check=True, capture_output=True, text=True)
        elapsed = time.time() - start_time
        print(f"✓ Compilation successful in {elapsed:.2f}s")
        return True
    except subprocess.CalledProcessError as e:
        print("✗ Compilation failed.")
        print(e.stderr)
        return False

def check_smiles_rdkit(smiles):
    """Helper function for multiprocessing: checks a single SMILES string."""
    return Chem.MolFromSmiles(smiles) is not None

import os

def get_rdkit_coverage(smiles_list):
    """Calculates parsing coverage for RDKit using multiprocessing."""
    print("─" * 80)
    print("Calculating RDKit coverage (in parallel)...")
    start_time = time.time()
    
    # Use 2 fewer cores than available, with a minimum of 1
    num_processes = max(1, os.cpu_count() - 2)
    print(f"  (Using {num_processes} of {os.cpu_count()} available cores)")
    
    with multiprocessing.Pool(processes=num_processes) as pool:
        results = pool.map(check_smiles_rdkit, smiles_list)
    
    success_count = sum(results)
            
    elapsed = time.time() - start_time
    total_count = len(smiles_list)
    coverage = (success_count / total_count) * 100 if total_count > 0 else 0
    
    print(f"✓ RDKit processed {total_count} molecules in {elapsed:.2f}s")
    print(f"  - Success: {success_count}")
    print(f"  - Failures: {total_count - success_count}")
    print(f"  - Coverage: {coverage:.2f}%")
    
    return coverage

def get_libsml_coverage(smiles_list):
    """Calculates parsing coverage for libsml using the compiled binary."""
    print("─" * 80)
    print(f"Calculating libsml coverage (using {BINARY_PATH.name})...")
    start_time = time.time()
    
    # Join all SMILES into a single string, separated by newlines
    smiles_input = "\n".join(smiles_list)
    
    try:
        result = subprocess.run(
            [str(BINARY_PATH)],
            input=smiles_input,
            capture_output=True,
            text=True,
            check=True
        )
        
        output_lines = result.stdout.strip().split('\n')
        
        # A success is any line that doesn't start with "ERROR"
        success_count = sum(1 for line in output_lines if line and not line.strip().startswith('ERROR'))

        elapsed = time.time() - start_time
        total_count = len(smiles_list)
        coverage = (success_count / total_count) * 100 if total_count > 0 else 0
        
        print(f"✓ libsml processed {total_count} molecules in {elapsed:.2f}s")
        print(f"  - Success: {success_count}")
        print(f"  - Failures: {total_count - success_count}")
        print(f"  - Coverage: {coverage:.2f}%")
        
        return coverage

    except FileNotFoundError:
        print(f"✗ Error: Benchmark binary not found at '{BINARY_PATH}'.")
        print("  Please compile it first.")
        return 0.0
    except subprocess.CalledProcessError as e:
        print("✗ Error running libsml benchmark tool.")
        print(e.stderr)
        return 0.0

def main():
    parser = argparse.ArgumentParser(description='Measure and compare parsing coverage of libsml and RDKit.')
    parser.add_argument(
        '--dataset',
        type=str,
        default=str(DEFAULT_DATASET),
        help=f'Path to the ChEMBL dataset CSV file. Defaults to {DEFAULT_DATASET}'
    )
    args = parser.parse_args()

    print(f"Using dataset: {args.dataset}")
    
    try:
        df = pd.read_csv(args.dataset)
        # Assuming the SMILES column is named 'canonical_smiles'
        if 'canonical_smiles' not in df.columns:
            print(f"✗ Error: The CSV file must contain a 'canonical_smiles' column.")
            return
        smiles_list = df['canonical_smiles'].tolist()
        print(f"Loaded {len(smiles_list)} molecules from dataset.")
    except FileNotFoundError:
        print(f"✗ Error: Dataset file not found at '{args.dataset}'")
        return
    except Exception as e:
        print(f"✗ An error occurred while reading the dataset: {e}")
        return

    # Step 1: Compile the C binary
    if not compile_libsml_binary():
        return

    # Step 2: Get RDKit coverage
    rdkit_coverage = get_rdkit_coverage(smiles_list)

    # Step 3: Get libsml coverage
    libsml_coverage = get_libsml_coverage(smiles_list)
    
    # Final Summary
    print("=" * 80)
    print("Coverage Comparison Summary")
    print("=" * 80)
    print(f"RDKit Coverage: {rdkit_coverage:.2f}%")
    print(f"libsml Coverage: {libsml_coverage:.2f}%")
    print("─" * 80)


if __name__ == '__main__':
    main()
