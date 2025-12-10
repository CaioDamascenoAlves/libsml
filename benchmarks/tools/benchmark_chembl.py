#!/usr/bin/env python3
"""
Benchmark massivo: libsml vs RDKit no ChEMBL dataset
Valida propriedades moleculares em escala (10k-100k compostos)
"""

import argparse
import sys
import time
from pathlib import Path
import pandas as pd
import numpy as np
from rdkit import Chem
from rdkit.Chem import Descriptors, Crippen, Lipinski
from scipy import stats
import json
import subprocess

def calculate_rdkit_properties(smiles):
    """Calcula propriedades usando RDKit 2025.9.3"""
    mol = Chem.MolFromSmiles(smiles)
    if mol is None:
        return None
    
    try:
        return {
            'logp': Crippen.MolLogP(mol),
            'tpsa': Descriptors.TPSA(mol),
            'mw': Descriptors.MolWt(mol),
            'hbd': Descriptors.NumHDonors(mol),
            'hba': Descriptors.NumHAcceptors(mol)
        }
    except Exception as e:
        return None

def calculate_libsml_properties(smiles, libsml_path):
    """Calcula propriedades usando libsml via CLI"""
    try:
        # Cria programa C temporário
        c_code = f"""
#include "{libsml_path}/include/smiles.h"
#include <stdio.h>

int main() {{
    SmilesGraph* graph = smiles_parse("{smiles}");
    if (!graph) {{
        printf("ERROR\\n");
        return 1;
    }}
    
    float logp = smiles_calculate_logp(graph);
    float tpsa = smiles_calculate_tpsa(graph);
    float mw = smiles_calculate_molecular_weight(graph);
    int hbd = smiles_count_hbd(graph);
    int hba = smiles_count_hba(graph);
    
    printf("%.4f,%.4f,%.4f,%d,%d\\n", logp, tpsa, mw, hbd, hba);
    
    smiles_graph_free(graph);
    return 0;
}}
"""
        # Compila e executa
        with open('/tmp/bench_libsml.c', 'w') as f:
            f.write(c_code)
        
        subprocess.run(['gcc', '-O3', '-o', '/tmp/bench_libsml', '/tmp/bench_libsml.c', 
                       '-I', f'{libsml_path}/include', '-lm'], 
                      check=True, capture_output=True)
        
        result = subprocess.run(['/tmp/bench_libsml'], capture_output=True, text=True, timeout=5)
        
        if result.returncode != 0 or result.stdout.strip() == 'ERROR':
            return None
        
        values = result.stdout.strip().split(',')
        return {
            'logp': float(values[0]),
            'tpsa': float(values[1]),
            'mw': float(values[2]),
            'hbd': int(values[3]),
            'hba': int(values[4])
        }
    except Exception as e:
        return None

def benchmark_dataset(input_csv, libsml_path, max_molecules=10000):
    """Executa benchmark em dataset ChEMBL"""
    print(f"{'='*80}")
    print(f"ChEMBL Benchmark: libsml vs RDKit 2025.9.3")
    print(f"{'='*80}")
    
    # Carrega dataset
    print(f"\nCarregando {input_csv}...")
    df = pd.read_csv(input_csv, nrows=max_molecules)
    print(f"✓ {len(df)} moléculas carregadas")
    
    # Coleta resultados
    results = []
    total = len(df)
    failed_rdkit = 0
    failed_libsml = 0
    
    print(f"\nProcessando moléculas...")
    start_time = time.time()
    
    for idx, row in df.iterrows():
        if (idx + 1) % 100 == 0:
            elapsed = time.time() - start_time
            rate = (idx + 1) / elapsed
            eta = (total - idx - 1) / rate
            print(f"\r  {idx+1}/{total} ({100*(idx+1)/total:.1f}%) - "
                  f"{rate:.0f} mol/s - ETA: {eta:.0f}s", end='', flush=True)
        
        smiles = row['canonical_smiles']
        chembl_id = row['chembl_id']
        
        # RDKit
        rdkit_props = calculate_rdkit_properties(smiles)
        if rdkit_props is None:
            failed_rdkit += 1
            continue
        
        # libsml
        libsml_props = calculate_libsml_properties(smiles, libsml_path)
        if libsml_props is None:
            failed_libsml += 1
            continue
        
        # Adiciona resultado
        results.append({
            'chembl_id': chembl_id,
            'smiles': smiles,
            'rdkit_logp': rdkit_props['logp'],
            'libsml_logp': libsml_props['logp'],
            'rdkit_tpsa': rdkit_props['tpsa'],
            'libsml_tpsa': libsml_props['tpsa'],
            'rdkit_mw': rdkit_props['mw'],
            'libsml_mw': libsml_props['mw'],
            'rdkit_hbd': rdkit_props['hbd'],
            'libsml_hbd': libsml_props['hbd'],
            'rdkit_hba': rdkit_props['hba'],
            'libsml_hba': libsml_props['hba']
        })
    
    elapsed = time.time() - start_time
    print(f"\n\n✓ Processamento concluído em {elapsed:.1f}s ({len(results)/elapsed:.0f} mol/s)")
    print(f"  Sucessos: {len(results)} moléculas")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml: {failed_libsml}")
    
    # Salva resultados brutos
    results_df = pd.DataFrame(results)
    output_path = Path(input_csv).parent.parent / 'results' / f'chembl_benchmark_{len(results)}.csv'
    results_df.to_csv(output_path, index=False)
    print(f"\n✓ Resultados salvos: {output_path}")
    
    return results_df

def statistical_analysis(df, output_dir):
    """Análise estatística detalhada"""
    print(f"\n{'='*80}")
    print("ANÁLISE ESTATÍSTICA")
    print(f"{'='*80}\n")
    
    properties = {
        'logp': 'LogP',
        'tpsa': 'TPSA (Ų)',
        'mw': 'Molecular Weight (Da)',
        'hbd': 'H-Bond Donors',
        'hba': 'H-Bond Acceptors'
    }
    
    stats_results = {}
    
    for prop, label in properties.items():
        rdkit_col = f'rdkit_{prop}'
        libsml_col = f'libsml_{prop}'
        
        # Remove NaN
        mask = df[rdkit_col].notna() & df[libsml_col].notna()
        rdkit_vals = df.loc[mask, rdkit_col].values
        libsml_vals = df.loc[mask, libsml_col].values
        
        # Estatísticas
        r, p_value = stats.pearsonr(rdkit_vals, libsml_vals)
        r2 = r ** 2
        rmse = np.sqrt(np.mean((rdkit_vals - libsml_vals) ** 2))
        mae = np.mean(np.abs(rdkit_vals - libsml_vals))
        slope, intercept, _, _, std_err = stats.linregress(rdkit_vals, libsml_vals)
        
        print(f"{label}:")
        print(f"  n = {len(rdkit_vals)}")
        print(f"  r = {r:.4f}")
        print(f"  r² = {r2:.4f}")
        print(f"  RMSE = {rmse:.4f}")
        print(f"  MAE = {mae:.4f}")
        print(f"  Linear fit: y = {slope:.3f}x + {intercept:.3f}")
        print(f"  p-value = {p_value:.2e}\n")
        
        stats_results[prop] = {
            'n': int(len(rdkit_vals)),
            'r': float(r),
            'r2': float(r2),
            'rmse': float(rmse),
            'mae': float(mae),
            'slope': float(slope),
            'intercept': float(intercept),
            'std_err': float(std_err),
            'p_value': float(p_value)
        }
    
    # Salva estatísticas
    stats_path = Path(output_dir) / f'chembl_statistics_{len(df)}.json'
    with open(stats_path, 'w') as f:
        json.dump(stats_results, f, indent=2)
    print(f"✓ Estatísticas salvas: {stats_path}")
    
    return stats_results

def main():
    parser = argparse.ArgumentParser(description='Benchmark ChEMBL: libsml vs RDKit')
    parser.add_argument('input', help='ChEMBL CSV file (e.g., chembl_small_10k.csv)')
    parser.add_argument('--libsml-path', default='/home/caio/Área de trabalho/libsml-git',
                       help='Path to libsml repository')
    parser.add_argument('--max-molecules', type=int, default=10000,
                       help='Maximum molecules to process')
    parser.add_argument('--output-dir', default=None,
                       help='Output directory for results')
    
    args = parser.parse_args()
    
    # Define output dir
    if args.output_dir is None:
        args.output_dir = Path(args.input).parent.parent / 'results'
    
    Path(args.output_dir).mkdir(parents=True, exist_ok=True)
    
    # Executa benchmark
    results_df = benchmark_dataset(args.input, args.libsml_path, args.max_molecules)
    
    # Análise estatística
    stats_results = statistical_analysis(results_df, args.output_dir)
    
    print(f"\n{'='*80}")
    print("BENCHMARK CONCLUÍDO!")
    print(f"{'='*80}")

if __name__ == '__main__':
    main()
