#!/usr/bin/env python3
"""
Quick coverage check: quantas moléculas do ChEMBL o libsml consegue parsear?
Source of truth para métricas de coverage.
"""

import sys
import csv
import subprocess
from pathlib import Path

def check_coverage(dataset_path, binary_path, limit=None):
    """Testa coverage do libsml em dataset ChEMBL"""

    # Ler SMILES do dataset
    smiles_list = []
    with open(dataset_path, 'r') as f:
        reader = csv.DictReader(f)
        for i, row in enumerate(reader):
            if limit and i >= limit:
                break
            smiles_list.append(row['canonical_smiles'])

    total = len(smiles_list)
    print(f"Testing {total} molecules from {dataset_path}")
    print("=" * 60)

    # Preparar input para libsml
    input_data = "\n".join(smiles_list) + "\n"

    # Executar libsml
    try:
        result = subprocess.run(
            [binary_path],
            input=input_data,
            capture_output=True,
            text=True,
            timeout=300  # 5 minutos timeout
        )

        if result.returncode != 0:
            print(f"ERROR: libsml exited with code {result.returncode}")
            print(f"Stderr: {result.stderr}")
            return

        # Contar sucessos e falhas
        output_lines = result.stdout.strip().split('\n')
        success = sum(1 for line in output_lines if line and line != 'ERROR')
        failed = total - success

        # Resultados
        coverage_pct = (success / total) * 100

        print(f"\nRESULTS:")
        print(f"  Total:    {total:,} molecules")
        print(f"  Success:  {success:,} ({coverage_pct:.2f}%)")
        print(f"  Failed:   {failed:,} ({100-coverage_pct:.2f}%)")
        print("=" * 60)

        # Output machine-readable
        print(f"\nCOVERAGE={coverage_pct:.2f}")
        print(f"SUCCESS={success}")
        print(f"FAILED={failed}")
        print(f"TOTAL={total}")

        return {
            'total': total,
            'success': success,
            'failed': failed,
            'coverage': coverage_pct
        }

    except subprocess.TimeoutExpired:
        print("ERROR: Timeout (>5 minutes)")
        return None
    except Exception as e:
        print(f"ERROR: {e}")
        return None

if __name__ == '__main__':
    import argparse

    parser = argparse.ArgumentParser(description='Check libsml coverage on ChEMBL')
    parser.add_argument('--dataset', default='datasets/chembl/chembl_small_10k.csv',
                       help='Path to ChEMBL dataset CSV')
    parser.add_argument('--binary', default='../build/benchmark_stdin_batch',
                       help='Path to libsml benchmark binary')
    parser.add_argument('--limit', type=int, default=None,
                       help='Limit number of molecules to test')

    args = parser.parse_args()

    # Verificar arquivos existem
    dataset = Path(args.dataset)
    binary = Path(args.binary)

    if not dataset.exists():
        print(f"ERROR: Dataset not found: {dataset}")
        sys.exit(1)

    if not binary.exists():
        print(f"ERROR: Binary not found: {binary}")
        sys.exit(1)

    # Executar teste
    result = check_coverage(dataset, binary, args.limit)

    if result is None:
        sys.exit(1)

    # Exit code baseado em coverage
    if result['coverage'] >= 95.0:
        sys.exit(0)  # Excelente
    elif result['coverage'] >= 90.0:
        sys.exit(0)  # Bom
    else:
        sys.exit(1)  # Precisa melhorar
