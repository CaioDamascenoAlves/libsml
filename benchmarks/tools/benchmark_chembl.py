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
import os
import multiprocessing

# Definir faixas razoáveis para as propriedades
PROPERTY_RANGES = {
    'logp': {'min': -10.0, 'max': 10.0}, # Valores típicos
    'tpsa': {'min': 0.0, 'max': 300.0},  # Valores típicos
    'mw': {'min': 0.0, 'max': 1000.0},   # Para moléculas pequenas a médias
    'hbd': {'min': 0, 'max': 20},
    'hba': {'min': 0, 'max': 20},
}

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

def _calculate_rdkit_properties_helper(smiles):
    """Função auxiliar para paralelização do RDKit."""
    return calculate_rdkit_properties(smiles)

def calculate_libsml_properties_batch(smiles_list, binary_path, timeout=600):
    """Calcula propriedades usando libsml via CLI em lote."""
    input_smiles = "\n".join(smiles_list) + "\n" # Adiciona newline final para consistência
    
    try:
        # Executa o binário libsml, passando SMILES via stdin
        process = subprocess.run(
            [binary_path],
            input=input_smiles,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False # Não levanta exceção para erros no subprocesso imediatamente
        )

        if process.returncode != 0:
            # logar o erro, stderr pode conter informações úteis
            sys.stderr.write(f"libsml binary exited with error code {process.returncode}\n")
            sys.stderr.write(f"Stderr: {process.stderr}\n")
            # Retorna uma lista de None para indicar falha em todas as SMILES neste lote
            return [None] * len(smiles_list)
        
        # Processa a saída linha por linha
        results = []
        output_lines = process.stdout.strip().split('\n')
        
        # Garante que o número de linhas de saída corresponde ao número de SMILES de entrada
        if len(output_lines) != len(smiles_list):
            sys.stderr.write(f"Mismatch in libsml output lines: expected {len(smiles_list)}, got {len(output_lines)}\n")
            sys.stderr.write(f"Output: {process.stdout}\n")
            return [None] * len(smiles_list) # Assumir falha para todas as SMILES
            
        for line in output_lines:
            if line == 'ERROR' or not line: # Linha vazia ou erro
                results.append(None)
            else:
                try:
                    values = line.split(',')
                    results.append({
                        'logp': float(values[0]),
                        'tpsa': float(values[1]),
                        'mw': float(values[2]),
                        'hbd': int(values[3]),
                        'hba': int(values[4])
                    })
                except (ValueError, IndexError) as e:
                    sys.stderr.write(f"Error parsing libsml output line '{line}': {e}\n")
                    results.append(None)
        return results
    except subprocess.TimeoutExpired:
        sys.stderr.write(f"libsml binary timed out after {timeout} seconds\n")
        return [None] * len(smiles_list)
    except Exception as e:
        sys.stderr.write(f"Error running libsml binary: {e}\n")
        return [None] * len(smiles_list)
    
    
def validate_property_ranges(results_df, property_ranges):
    """
    Valida se as propriedades calculadas estão dentro de faixas razoáveis.
    Retorna uma lista de falhas de validação.
    """
    validation_failures = []
    for index, row in results_df.iterrows():
        smiles = row['smiles']
        chembl_id = row['chembl_id']
        
        for prop, limits in property_ranges.items():
            libsml_val = row.get(f'libsml_{prop}')
            rdkit_val = row.get(f'rdkit_{prop}')
            
            # Valida libsml
            if libsml_val is not None:
                if libsml_val < limits['min'] or libsml_val > limits['max']:
                    validation_failures.append({
                        'chembl_id': chembl_id,
                        'smiles': smiles,
                        'property': prop,
                        'value': libsml_val,
                        'limits': limits,
                        'source': 'libsml',
                        'reason': f"Value {libsml_val} out of expected range ({limits['min']}-{limits['max']})"
                    })
            
            # Valida RDKit
            if rdkit_val is not None:
                if rdkit_val < limits['min'] or rdkit_val > limits['max']:
                    validation_failures.append({
                        'chembl_id': chembl_id,
                        'smiles': smiles,
                        'property': prop,
                        'value': rdkit_val,
                        'limits': limits,
                        'source': 'RDKit',
                        'reason': f"Value {rdkit_val} out of expected range ({limits['min']}-{limits['max']})"
                    })
    return validation_failures
    
def benchmark_dataset(input_csv, binary_path, max_molecules=None, output_file_path=None):
    """Executa benchmark em dataset ChEMBL"""
    print(f"{'='*80}")
    print(f"ChEMBL Benchmark: libsml vs RDKit 2025.9.3")
    print(f"{'='*80}")
    
    # Carrega dataset
    print(f"\nCarregando {input_csv}...")
    df = pd.read_csv(input_csv, nrows=max_molecules) if max_molecules is not None else pd.read_csv(input_csv)
    print(f"✓ {len(df)} moléculas carregadas")
    
    # Validação de colunas essenciais no DataFrame
    required_columns = ['canonical_smiles', 'chembl_id']
    for col in required_columns:
        if col not in df.columns:
            sys.stderr.write(f"Erro: O arquivo CSV de entrada deve conter a coluna '{col}'.\n")
            sys.exit(1)
    
    # Filtra linhas onde 'canonical_smiles' ou 'chembl_id' são nulas
    df.dropna(subset=['canonical_smiles', 'chembl_id'], inplace=True)
    print(f"✓ {len(df)} moléculas válidas após verificar colunas e nulos.")
    
    total = len(df)
    failed_rdkit = 0
    
    failed_rdkit_molecules = [] # Para coletar moléculas que falharam no RDKit

    print(f"\nProcessando moléculas...")
    
    # 1. Processar RDKit e coletar SMILES para libsml (agora em paralelo)
    rdkit_start_time = time.time()
    print(f"\nCalculando propriedades RDKit (em paralelo)...")
    num_processes = max(1, os.cpu_count() - 2) # Usar 2 núcleos a menos que o total, mínimo de 1
    print(f"  (Usando {num_processes} de {os.cpu_count()} núcleos disponíveis para RDKit)")

    rdkit_results = []
    smiles_for_libsml = [] # Esta lista vai armazenar apenas as SMILES que RDKit conseguiu processar
    
    # Coletar todas as SMILES e IDs para o processamento paralelo
    all_smiles_ids = [(row['canonical_smiles'], row['chembl_id']) for _, row in df.iterrows()]
    all_smiles_list = [item[0] for item in all_smiles_ids]
    
    with multiprocessing.Pool(processes=num_processes) as pool:
        # Mapeia a função _calculate_rdkit_properties_helper para todas as SMILES
        rdkit_props_list = pool.map(_calculate_rdkit_properties_helper, all_smiles_list)

    for i, (smiles, chembl_id) in enumerate(all_smiles_ids):
        rdkit_props = rdkit_props_list[i]
        if rdkit_props is None:
            failed_rdkit += 1
            failed_rdkit_molecules.append({'chembl_id': chembl_id, 'smiles': smiles, 'reason': 'RDKit parse failed'})
        else:
            rdkit_results.append({
                'chembl_id': chembl_id, 'smiles': smiles,
                'rdkit_logp': rdkit_props['logp'], 'rdkit_tpsa': rdkit_props['tpsa'],
                'rdkit_mw': rdkit_props['mw'], 'rdkit_hbd': rdkit_props['hbd'], 'rdkit_hba': rdkit_props['hba']
            })
            smiles_for_libsml.append(smiles) # Apenas SMILES processadas com sucesso pelo RDKit vão para libsml

    rdkit_elapsed = time.time() - rdkit_start_time
    print(f"\n✓ RDKit processamento concluído em {rdkit_elapsed:.1f}s")
    print(f"  Moléculas processadas com sucesso (RDKit): {len(rdkit_results)}")
    print(f"  Falhas RDKit: {failed_rdkit}")

    # 2. Processar libsml em lote
    print(f"\nProcessando {len(smiles_for_libsml)} moléculas com libsml (em lote)...")
    libsml_start_time = time.time()
    libsml_batch_results = calculate_libsml_properties_batch(smiles_for_libsml, binary_path)
    libsml_elapsed = time.time() - libsml_start_time
    print(f"✓ libsml processamento em lote concluído em {libsml_elapsed:.1f}s")

    # 3. Combinar resultados
    final_results = []
    failed_libsml = 0
    failed_libsml_molecules = [] # Para coletar moléculas que falharam no libsml
    for i, rdkit_res in enumerate(rdkit_results):
        libsml_res = libsml_batch_results[i]
        if libsml_res is None:
            failed_libsml += 1
            failed_libsml_molecules.append({'chembl_id': rdkit_res['chembl_id'], 'smiles': rdkit_res['smiles'], 'reason': 'libsml parse failed'})
            final_results.append({**rdkit_res, **{'libsml_logp': None, 'libsml_tpsa': None, 'libsml_mw': None, 'libsml_hbd': None, 'libsml_hba': None}})
        else:
            final_results.append({**rdkit_res, **{
                'libsml_logp': libsml_res['logp'], 'libsml_tpsa': libsml_res['tpsa'],
                'libsml_mw': libsml_res['mw'], 'libsml_hbd': libsml_res['hbd'],
                'libsml_hba': libsml_res['hba']
            }})
    
    print(f"\n{'='*80}")
    print(f"Processamento de Benchmark Concluído")
    print(f"{'='*80}")
    print(f"  Total de moléculas no dataset: {total}")
    print(f"  Moléculas usadas na comparação (RDKit sucesso): {len(rdkit_results)}")
    print(f"  Falhas RDKit: {failed_rdkit}")
    print(f"  Falhas libsml (entre as processadas): {failed_libsml}")

    # Salva relatório de falhas
    if (failed_rdkit_molecules or failed_libsml_molecules) and output_file_path:
        failure_report_path = output_file_path.parent / (output_file_path.stem + "_failures.json")
        with open(failure_report_path, 'w') as f:
            json.dump({
                'rdkit_failures': failed_rdkit_molecules,
                'libsml_failures': failed_libsml_molecules
            }, f, indent=2)
        print(f"✓ Relatório de falhas salvo: {failure_report_path}")
    
    # Salva resultados brutos
    results_df = pd.DataFrame(final_results)
    results_df.to_csv(output_file_path, index=False)
    print(f"\n✓ Resultados salvos: {output_file_path}")
    
    # 4. Validação de faixa de valores
    print(f"\nRealizando validação de faixa de valores...")
    range_validation_failures = validate_property_ranges(results_df, PROPERTY_RANGES)
    if range_validation_failures:
        validation_report_path = output_file_path.parent / (output_file_path.stem + "_range_validation_failures.json")
        with open(validation_report_path, 'w') as f:
            json.dump(range_validation_failures, f, indent=2)
        print(f"✗ Validação de faixa de valores encontrou {len(range_validation_failures)} falhas. Relatório salvo: {validation_report_path}")
    else:
        print(f"✓ Validação de faixa de valores concluída sem falhas.")
    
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
    parser.add_argument('--input', required=True, help='ChEMBL CSV file (e.g., chembl_small_10k.csv)')
    parser.add_argument('--output', required=True, help='Output CSV file for results')
    parser.add_argument('--binary', required=True, help='Path to libsml benchmark_stdin_batch executable')
    parser.add_argument('--max-molecules', type=int, default=None,
                       help='Maximum molecules to process')
    
    args = parser.parse_args()
    
    # 1. Validação de argumentos e arquivos
    input_file_path = Path(args.input)
    if not input_file_path.exists():
        sys.stderr.write(f"Erro: Arquivo de entrada '{input_file_path}' não encontrado.\n")
        sys.exit(1)
    if not input_file_path.is_file():
        sys.stderr.write(f"Erro: O caminho '{input_file_path}' não aponta para um arquivo.\n")
        sys.exit(1)

    binary_file_path = Path(args.binary)
    if not binary_file_path.exists() or not binary_file_path.is_file():
        sys.stderr.write(f"Erro: Binário libsml '{args.binary}' não encontrado ou não é um arquivo executável.\n")
        sys.exit(1)
    
    output_file_path = Path(args.output)
    output_dir_path = output_file_path.parent
    output_dir_path.mkdir(parents=True, exist_ok=True) # Garante que o diretório de saída exista
    
    # Executa benchmark
    results_df = benchmark_dataset(args.input, args.binary, args.max_molecules, output_file_path)
    
    # Análise estatística
    stats_results = statistical_analysis(results_df, output_dir_path)
    
    print(f"\n{'='*80}")
    print("BENCHMARK CONCLUÍDO!")
    print(f"{'='*80}")

if __name__ == '__main__':
    main()
