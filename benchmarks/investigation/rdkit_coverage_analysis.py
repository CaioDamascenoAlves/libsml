#!/usr/bin/env python3
"""
Analisa a taxa de sucesso (cobertura) do RDKit no dataset Tox21.

Este script mede quantas moléculas do dataset tox21_smiles.csv o RDKit
consegue processar com sucesso, tanto com a sanitização ligada quanto desligada.
Isso é crucial para uma comparação justa com a libsml.
"""

import csv
from rdkit import Chem
from rdkit import RDLogger

# Suprimir avisos do RDKit para uma saída mais limpa
RDLogger.DisableLog('rdApp.*')

DATASET_PATH = "benchmarks/datasets/tox21_smiles.csv"

def analyze_rdkit_coverage(smiles_list, sanitize):
    """
    Analisa a taxa de sucesso de parsing do RDKit para uma lista de SMILES.
    """
    success_count = 0
    total_count = len(smiles_list)

    for smiles in smiles_list:
        if not isinstance(smiles, str):
            continue
        mol = Chem.MolFromSmiles(smiles, sanitize=sanitize)
        if mol is not None:
            success_count += 1
            
    return success_count, total_count

def main():
    print("="*70)
    print("Análise de Cobertura do RDKit no Dataset Tox21")
    print("="*70)

    smiles_list = []
    try:
        with open(DATASET_PATH, 'r') as f:
            reader = csv.reader(f)
            next(reader) # Pular cabeçalho
            for row in reader:
                if row:
                    smiles_list.append(row[-1])
        print(f"Dataset '{DATASET_PATH}' carregado com sucesso.")
        print(f"Total de moléculas para análise: {len(smiles_list)}\n")
    except Exception as e:
        print(f"Erro ao carregar o dataset: {e}")
        return

    # --- Análise com sanitize=True (Padrão do RDKit) ---
    print("[1] Analisando RDKit COM sanitização (sanitize=True)...")
    success_true, total_true = analyze_rdkit_coverage(smiles_list, sanitize=True)
    coverage_true = (success_true / total_true) * 100 if total_true > 0 else 0
    
    print(f"  Sucesso: {success_true}/{total_true}")
    print(f"  Taxa de Sucesso: {coverage_true:.2f}%\n")

    # --- Análise com sanitize=False ---
    print("[2] Analisando RDKit SEM sanitização (sanitize=False)...")
    success_false, total_false = analyze_rdkit_coverage(smiles_list, sanitize=False)
    coverage_false = (success_false / total_false) * 100 if total_false > 0 else 0

    print(f"  Sucesso: {success_false}/{total_false}")
    print(f"  Taxa de Sucesso: {coverage_false:.2f}%\n")
    
    print("="*70)
    print("Conclusão Preliminar:")
    print("  - A sanitização do RDKit é robusta, mas também rejeita algumas moléculas.")
    print("  - Sem sanitização, o RDKit é mais permissivo, similar ao 'Syntax Only' da libsml.")
    print("="*70)



if __name__ == "__main__":
    main()
