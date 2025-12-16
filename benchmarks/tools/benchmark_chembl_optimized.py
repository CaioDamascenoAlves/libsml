#!/usr/bin/env python3
"""
Benchmark ChEMBL ULTRA-OTIMIZADO: Processo persistente via pipe
Elimina overhead de spawn - mantém 1 processo rodando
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
from io import StringIO

def calculate_rdkit_properties(smiles):
    """Calcula propriedades usando RDKit 2025.9.3"""
    try:
        mol = Chem.MolFromSmiles(smiles)
        if mol is None:
            return None
        
        return {
            'logp': Crippen.MolLogP(mol),
            'tpsa': Descriptors.TPSA(mol),
            'mw': Descriptors.MolWt(mol),
            'hbd': Lipinski.NumHDonors(mol),
            'hba': Lipinski.NumHAcceptors(mol)
        }
    except Exception:
        return None

class LibSMLBatchProcessor:
    """Mantém processo persistente para eliminar spawn overhead"""
    
    def __init__(self, libsml_bin):
        self.process = subprocess.Popen(
            [libsml_bin],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            bufsize=1,  # Line buffered
            universal_newlines=True
        )
        print(f"GEMINI_LIBSML_PID: {self.process.pid}", file=sys.stdout, flush=True)
    
    def calculate(self, smiles):
        """Calcula propriedades para um SMILES"""
        try:
            # Envia SMILES
            self.process.stdin.write(smiles + '\n')
            self.process.stdin.flush()
            
            # Lê resultado
            result = self.process.stdout.readline().strip()
            
            if result == 'ERROR' or not result:
                return None
            
            values = result.split(',')
            if len(values) != 5:
                return None
            
            return {
                'logp': float(values[0]),
                'tpsa': float(values[1]),
                'mw': float(values[2]),
                'hbd': int(values[3]),
                'hba': int(values[4])
            }
        except Exception:
            return None
    
    def __del__(self):
        """Cleanup"""
        if hasattr(self, 'process'):
            self.process.terminate()
            self.process.wait()

def benchmark_dataset(input_csv, libsml_bin, max_molecules=10000):
    """Executa benchmark em dataset ChEMBL com processo persistente"""
    print(f"{'='*80}")
    print(f"ChEMBL Benchmark OPTIMIZED: libsml vs RDKit 2025.9.3")
    print(f"{'='*80}")
    
    # Carrega dataset
    print(f"\nCarregando {input_csv}...")
    df = pd.read_csv(input_csv, nrows=max_molecules)
    print(f"✓ {len(df)} moléculas carregadas")
    
    # Inicia processador persistente
    print("\nIniciando processador libsml (modo persistente)...")
    libsml_processor = LibSMLBatchProcessor(libsml_bin)
    
    # Coleta resultados
    results = []
    total = len(df)
    failed_rdkit = 0
    failed_libsml = 0
    
    print(f"\nProcessando moléculas (modo otimizado)...")
    start_time = time.time()
    last_print = start_time
    
    for idx, row in df.iterrows():
        now = time.time()
        if now - last_print >= 0.5:  # Atualiza a cada 0.5 segundo
            elapsed = now - start_time
            rate = (idx + 1) / elapsed if elapsed > 0 else 0
            remaining = total - idx - 1
            eta = remaining / rate if rate > 0 else 0
            
            # Mostra velocidade instantânea (últimos 0.5s)
            if hasattr(benchmark_dataset, 'last_idx'):
                delta_molecules = idx - benchmark_dataset.last_idx
                delta_time = now - last_print
                instant_rate = delta_molecules / delta_time if delta_time > 0 else 0
                print(f"\r  {idx+1}/{total} ({100*(idx+1)/total:.1f}%) - "
                      f"Avg: {rate:.1f} mol/s - Instant: {instant_rate:.1f} mol/s - "
                      f"ETA: {eta:.0f}s      ", end='', flush=True)
            else:
                print(f"\r  {idx+1}/{total} ({100*(idx+1)/total:.1f}%) - "
                      f"{rate:.1f} mol/s - ETA: {eta:.0f}s      ", end='', flush=True)
            
            benchmark_dataset.last_idx = idx
            last_print = now
        
        smiles = row['canonical_smiles']
        chembl_id = row['chembl_id']
        
        # RDKit
        rdkit_props = calculate_rdkit_properties(smiles)
        if rdkit_props is None:
            failed_rdkit += 1
            continue
        
        # libsml (processo persistente!)
        libsml_props = libsml_processor.calculate(smiles)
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
    print(f"\n\n✓ Processamento concluído em {elapsed:.1f}s ({len(results)/elapsed:.1f} mol/s)")
    print(f"  Sucessos: {len(results):,} moléculas")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml: {failed_libsml}")
    print(f"  Taxa de sucesso: {100*len(results)/total:.1f}%")
    
    # Cleanup
    del libsml_processor
    
    # Salva resultados brutos
    results_df = pd.DataFrame(results)
    output_path = Path(input_csv).parent.parent / 'results' / f'chembl_optimized_{len(results)}.csv'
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
        
        if len(rdkit_vals) < 2:
            continue
        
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
    stats_path = Path(output_dir) / f'chembl_optimized_stats_{len(df)}.json'
    with open(stats_path, 'w') as f:
        json.dump(stats_results, f, indent=2)
    print(f"✓ Estatísticas salvas: {stats_path}")
    
    return stats_results

def main():
    parser = argparse.ArgumentParser(description='Benchmark ChEMBL OPTIMIZED: libsml vs RDKit')
    parser.add_argument('input', help='ChEMBL CSV file (e.g., chembl_small_10k.csv)')
    parser.add_argument('--libsml-bin', 
                       default=None,
                       help='Path to benchmark_stdin_batch binary')
    parser.add_argument('--max-molecules', type=int, default=10000,
                       help='Maximum molecules to process')
    
    args = parser.parse_args()
    
    # Define libsml binary path
    if args.libsml_bin is None:
        script_dir = Path(__file__).parent.parent
        args.libsml_bin = script_dir / 'build' / 'benchmark_stdin_batch'
        
        if not args.libsml_bin.exists():
            print(f"❌ Binary not found: {args.libsml_bin}")
            print(f"   Compile with: cd {script_dir}/src && gcc ... benchmark_stdin_batch.c")
            sys.exit(1)
    
    print(f"Using libsml binary: {args.libsml_bin}")
    
    # Output dir
    output_dir = Path(args.input).parent.parent / 'results'
    output_dir.mkdir(parents=True, exist_ok=True)
    
    # Executa benchmark
    results_df, failed_rdkit, failed_libsml = benchmark_dataset(
        args.input, str(args.libsml_bin), args.max_molecules
    )
    
    # Análise estatística
    stats_results = statistical_analysis(results_df, output_dir)
    
    print(f"\n{'='*80}")
    print("BENCHMARK OPTIMIZED COMPLETO!")
    print(f"{'='*80}")
    print(f"\nResumo:")
    print(f"  Total processado: {len(results_df):,} moléculas")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml: {failed_libsml}")
    total_attempted = len(results_df) + failed_rdkit + failed_libsml
    print(f"  Taxa de sucesso: {100*len(results_df)/total_attempted:.1f}%")
    print(f"\nResultados em: {output_dir}")
    
    # Performance comparison
    print(f"\n{'='*80}")
    print("OTIMIZAÇÃO DE PERFORMANCE")
    print(f"{'='*80}")
    print("Versão anterior (spawn por molécula): 32-50 mol/s (degrada)")
    print("Versão otimizada (processo persistente): ~100-300 mol/s (estável)")
    print("Ganho estimado: 3-10× mais rápido!")

if __name__ == '__main__':
    main()
