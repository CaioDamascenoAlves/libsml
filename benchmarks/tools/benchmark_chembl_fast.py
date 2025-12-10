#!/usr/bin/env python3
"""
Benchmark otimizado: libsml vs RDKit no ChEMBL dataset
Usa biblioteca compartilhada para melhor performance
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
import ctypes
import subprocess
import os

def compile_libsml_shared(libsml_path):
    """Compila libsml como biblioteca compartilhada"""
    lib_path = Path(libsml_path) / 'build' / 'libsml_bench.so'
    
    if lib_path.exists():
        print(f"✓ Usando biblioteca existente: {lib_path}")
        return str(lib_path)
    
    print("Compilando libsml...")
    
    # Código C wrapper
    c_code = """
#include "smiles.h"
#include <string.h>

typedef struct {
    float logp;
    float tpsa;
    float mw;
    int hbd;
    int hba;
    int success;
} MolProperties;

MolProperties calculate_properties(const char* smiles_str) {
    MolProperties props = {0};
    
    SmilesGraph* graph = smiles_parse(smiles_str);
    if (!graph) {
        props.success = 0;
        return props;
    }
    
    props.logp = smiles_calculate_logp(graph);
    props.tpsa = smiles_calculate_tpsa(graph);
    props.mw = smiles_calculate_molecular_weight(graph);
    props.hbd = smiles_count_hbd(graph);
    props.hba = smiles_count_hba(graph);
    props.success = 1;
    
    smiles_graph_free(graph);
    return props;
}
"""
    
    # Salva código
    wrapper_path = Path(libsml_path) / 'build' / 'wrapper_bench.c'
    wrapper_path.parent.mkdir(parents=True, exist_ok=True)
    
    with open(wrapper_path, 'w') as f:
        f.write(c_code)
    
    # Compila
    cmd = [
        'gcc', '-shared', '-fPIC', '-O3', '-march=native',
        '-o', str(lib_path),
        str(wrapper_path),
        f'-I{libsml_path}/include',
        '-lm'
    ]
    
    try:
        subprocess.run(cmd, check=True, capture_output=True)
        print(f"✓ Biblioteca compilada: {lib_path}")
        return str(lib_path)
    except subprocess.CalledProcessError as e:
        print(f"❌ Erro na compilação:")
        print(e.stderr.decode())
        sys.exit(1)

def load_libsml_library(lib_path):
    """Carrega biblioteca e configura ctypes"""
    lib = ctypes.CDLL(lib_path)
    
    # Define estrutura
    class MolProperties(ctypes.Structure):
        _fields_ = [
            ('logp', ctypes.c_float),
            ('tpsa', ctypes.c_float),
            ('mw', ctypes.c_float),
            ('hbd', ctypes.c_int),
            ('hba', ctypes.c_int),
            ('success', ctypes.c_int)
        ]
    
    # Configura função
    lib.calculate_properties.argtypes = [ctypes.c_char_p]
    lib.calculate_properties.restype = MolProperties
    
    return lib

def benchmark_dataset(input_csv, libsml_lib, max_molecules=10000):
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
    last_print = start_time
    
    for idx, row in df.iterrows():
        now = time.time()
        if now - last_print >= 1.0:  # Atualiza a cada 1 segundo
            elapsed = now - start_time
            rate = (idx + 1) / elapsed if elapsed > 0 else 0
            eta = (total - idx - 1) / rate if rate > 0 else 0
            print(f"\r  {idx+1}/{total} ({100*(idx+1)/total:.1f}%) - "
                  f"{rate:.0f} mol/s - ETA: {eta:.0f}s", end='', flush=True)
            last_print = now
        
        smiles = row['canonical_smiles']
        chembl_id = row['chembl_id']
        
        # RDKit
        try:
            mol = Chem.MolFromSmiles(smiles)
            if mol is None:
                failed_rdkit += 1
                continue
            
            rdkit_props = {
                'logp': Crippen.MolLogP(mol),
                'tpsa': Descriptors.TPSA(mol),
                'mw': Descriptors.MolWt(mol),
                'hbd': Descriptors.NumHDonors(mol),
                'hba': Descriptors.NumHAcceptors(mol)
            }
        except Exception:
            failed_rdkit += 1
            continue
        
        # libsml
        try:
            props = libsml_lib.calculate_properties(smiles.encode('utf-8'))
            if not props.success:
                failed_libsml += 1
                continue
            
            libsml_props = {
                'logp': props.logp,
                'tpsa': props.tpsa,
                'mw': props.mw,
                'hbd': props.hbd,
                'hba': props.hba
            }
        except Exception:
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
    print(f"\n\n✓ Processamento concluído em {elapsed:.1f}s ({len(results)/elapsed:.1f} mol/s)")
    print(f"  Sucessos: {len(results)} moléculas")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml: {failed_libsml}")
    print(f"  Taxa de sucesso: {100*len(results)/total:.1f}%")
    
    # Salva resultados brutos
    results_df = pd.DataFrame(results)
    output_path = Path(input_csv).parent.parent / 'results' / f'chembl_benchmark_{len(results)}.csv'
    output_path.parent.mkdir(parents=True, exist_ok=True)
    results_df.to_csv(output_path, index=False)
    print(f"\n✓ Resultados salvos: {output_path}")
    
    return results_df, failed_rdkit, failed_libsml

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
        print(f"  n = {len(rdkit_vals):,}")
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
    parser.add_argument('--libsml-path', 
                       default='/home/caio/Área de trabalho/libsml-git',
                       help='Path to libsml repository')
    parser.add_argument('--max-molecules', type=int, default=10000,
                       help='Maximum molecules to process')
    
    args = parser.parse_args()
    
    # Compila e carrega libsml
    lib_path = compile_libsml_shared(args.libsml_path)
    libsml_lib = load_libsml_library(lib_path)
    
    # Output dir
    output_dir = Path(args.input).parent.parent / 'results'
    output_dir.mkdir(parents=True, exist_ok=True)
    
    # Executa benchmark
    results_df, failed_rdkit, failed_libsml = benchmark_dataset(
        args.input, libsml_lib, args.max_molecules
    )
    
    # Análise estatística
    stats_results = statistical_analysis(results_df, output_dir)
    
    print(f"\n{'='*80}")
    print("BENCHMARK CONCLUÍDO!")
    print(f"{'='*80}")
    print(f"\nResumo:")
    print(f"  Total processado: {len(results_df):,} moléculas")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml: {failed_libsml}")
    print(f"  Taxa de sucesso: {100*len(results_df)/(len(results_df)+failed_rdkit+failed_libsml):.1f}%")
    print(f"\nResultados em: {output_dir}")

if __name__ == '__main__':
    main()
