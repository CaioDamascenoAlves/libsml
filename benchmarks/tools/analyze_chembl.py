#!/usr/bin/env python3
"""
Análise do dataset ChEMBL 36
Gera estatísticas e subsets para benchmarking
"""

import gzip
import pandas as pd
from pathlib import Path

def load_chembl(filepath, nrows=None):
    """Carrega ChEMBL chemreps file"""
    print(f"Carregando {filepath}...")

    if filepath.endswith('.gz'):
        with gzip.open(filepath, 'rt') as f:
            df = pd.read_csv(f, sep='\t', nrows=nrows)
    else:
        df = pd.read_csv(filepath, sep='\t', nrows=nrows)

    print(f"✓ Carregado: {len(df):,} compostos")
    return df

def analyze_dataset(df):
    """Análise estatística do dataset"""
    print("\n" + "="*60)
    print("ESTATÍSTICAS DO DATASET")
    print("="*60)

    print(f"\nTotal de compostos: {len(df):,}")
    print(f"Colunas: {', '.join(df.columns)}")

    # SMILES statistics
    if 'canonical_smiles' in df.columns:
        smiles_lengths = df['canonical_smiles'].str.len()
        print(f"\nComprimento SMILES:")
        print(f"  Média: {smiles_lengths.mean():.1f} caracteres")
        print(f"  Mediana: {smiles_lengths.median():.0f} caracteres")
        print(f"  Min: {smiles_lengths.min()}")
        print(f"  Max: {smiles_lengths.max()}")

        # Distribuição por tamanho
        print(f"\nDistribuição por tamanho:")
        print(f"  < 50 chars: {(smiles_lengths < 50).sum():,} ({(smiles_lengths < 50).sum()/len(df)*100:.1f}%)")
        print(f"  50-100 chars: {((smiles_lengths >= 50) & (smiles_lengths < 100)).sum():,}")
        print(f"  100-200 chars: {((smiles_lengths >= 100) & (smiles_lengths < 200)).sum():,}")
        print(f"  > 200 chars: {(smiles_lengths >= 200).sum():,}")

    # Valores ausentes
    print(f"\nValores ausentes:")
    for col in df.columns:
        missing = df[col].isna().sum()
        if missing > 0:
            print(f"  {col}: {missing:,} ({missing/len(df)*100:.1f}%)")

def create_subsets(df, output_dir):
    """Cria subsets para benchmarking"""
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    print("\n" + "="*60)
    print("CRIANDO SUBSETS")
    print("="*60)

    # Remove linhas sem SMILES
    df_clean = df.dropna(subset=['canonical_smiles'])
    print(f"\nDataset limpo: {len(df_clean):,} compostos")

    # Subset 1: Small (10k moléculas - para testes rápidos)
    small = df_clean.sample(n=min(10000, len(df_clean)), random_state=42)
    small_path = output_dir / "chembl_small_10k.csv"
    small.to_csv(small_path, index=False)
    print(f"✓ Small subset (10k): {small_path}")

    # Subset 2: Medium (100k moléculas - para validação)
    medium = df_clean.sample(n=min(100000, len(df_clean)), random_state=42)
    medium_path = output_dir / "chembl_medium_100k.csv"
    medium.to_csv(medium_path, index=False)
    print(f"✓ Medium subset (100k): {medium_path}")

    # Subset 3: Drug-like (filtro Lipinski - estimado por tamanho de SMILES)
    # SMILES típico de drug-like: 30-100 caracteres (aprox MW 200-500)
    smiles_len = df_clean['canonical_smiles'].str.len()
    druglike = df_clean[(smiles_len >= 30) & (smiles_len <= 100)]
    druglike_path = output_dir / "chembl_druglike.csv"
    druglike.to_csv(druglike_path, index=False)
    print(f"✓ Drug-like subset ({len(druglike):,}): {druglike_path}")

    # Subset 4: SMILES only (para benchmarks de parsing puro)
    smiles_only_path = output_dir / "chembl_smiles_only.txt"
    df_clean['canonical_smiles'].to_csv(smiles_only_path, index=False, header=False)
    print(f"✓ SMILES only (parsing benchmark): {smiles_only_path}")

    return {
        'small': small_path,
        'medium': medium_path,
        'druglike': druglike_path,
        'smiles_only': smiles_only_path
    }

def main():
    import argparse

    parser = argparse.ArgumentParser(description='Analyze ChEMBL dataset')
    parser.add_argument('input', help='Input ChEMBL chemreps file (txt or txt.gz)')
    parser.add_argument('--nrows', type=int, default=None, help='Load only N rows (for testing)')
    parser.add_argument('--output-dir', default='./subsets', help='Output directory for subsets')
    parser.add_argument('--skip-subsets', action='store_true', help='Skip subset creation')

    args = parser.parse_args()

    # Carregar dataset
    df = load_chembl(args.input, nrows=args.nrows)

    # Análise
    analyze_dataset(df)

    # Criar subsets (a menos que --skip-subsets)
    if not args.skip_subsets:
        subsets = create_subsets(df, args.output_dir)

        print("\n" + "="*60)
        print("PRÓXIMOS PASSOS")
        print("="*60)
        print("\n1. Use os subsets criados para benchmarking:")
        print(f"   - Small (10k): Testes rápidos")
        print(f"   - Medium (100k): Validação robusta")
        print(f"   - Drug-like: Análise farmacêutica")
        print(f"   - SMILES only: Benchmark de parsing puro")
        print("\n2. Execute benchmarks:")
        print(f"   cd benchmarks/src")
        print(f"   make benchmark")

if __name__ == "__main__":
    main()
