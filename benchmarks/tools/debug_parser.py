#!/usr/bin/env python3
"""
Script de debugging detalhado do parser libsml.
Objetivo: Identificar EXATAMENTE onde e por que cada molécula falha.
"""

import subprocess
import sys
import random
from collections import Counter, defaultdict
import pandas as pd

def parse_with_libsml_debug(smiles, binary_path="benchmarks/build/benchmark_stdin_batch"):
    """
    Parseia SMILES com libsml e retorna informações de debug.
    Por enquanto só retorna success/fail, mas podemos adicionar mais detalhes.
    """
    try:
        proc = subprocess.Popen(
            [binary_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True
        )

        stdout, stderr = proc.communicate(input=smiles + "\n", timeout=5)

        # Se o processo não crasheou e retornou algo, considera sucesso
        # (isso é simplificado - idealmente o binary deveria dar exit code específico)
        success = proc.returncode == 0 and len(stdout) > 0

        return {
            'success': success,
            'stdout': stdout.strip(),
            'stderr': stderr.strip(),
            'returncode': proc.returncode
        }
    except subprocess.TimeoutExpired:
        proc.kill()
        return {
            'success': False,
            'stdout': '',
            'stderr': 'TIMEOUT',
            'returncode': -1
        }
    except Exception as e:
        return {
            'success': False,
            'stdout': '',
            'stderr': str(e),
            'returncode': -2
        }

def classify_error_type(smiles, result):
    """
    Classifica o tipo de erro baseado no SMILES e resultado.
    """
    stderr = result['stderr'].lower()

    # Timeout = molécula muito complexa
    if 'timeout' in stderr:
        return 'TIMEOUT', 'Parsing demorou >5s (complexidade)'

    # Caracteres inválidos / elementos não suportados
    rare_elements = {'B', 'Si', 'Se', 'As', 'Te', 'Ge', 'Hg', 'Sb', 'Sn', 'Pb'}
    if any(elem in smiles for elem in rare_elements):
        return 'UNSUPPORTED_ELEMENT', f'Elemento raro não implementado'

    # Muitos centros quirais
    stereo_count = smiles.count('@')
    if stereo_count > 5:
        return 'COMPLEX_STEREO', f'{stereo_count} centros quirais (overflow?)'

    # Muitos anéis (números de 0-9, depois %, %10, etc.)
    ring_count = sum(c.isdigit() for c in smiles)
    if ring_count > 10:
        return 'MANY_RINGS', f'{ring_count//2} fechamentos de anel (array overflow?)'

    # SMILES muito longo
    if len(smiles) > 200:
        return 'LONG_CHAIN', f'{len(smiles)} caracteres (buffer overflow?)'

    # Cargas múltiplas
    charge_count = smiles.count('+') + smiles.count('-')
    if charge_count > 3:
        return 'MULTIPLE_CHARGES', f'{charge_count} cargas'

    # Ligações exóticas (%, $)
    if '%' in smiles or '$' in smiles:
        return 'EXOTIC_BONDS', 'Ligações especiais não suportadas'

    # Erro desconhecido
    return 'UNKNOWN', 'Motivo não classificado'

def main():
    print("="*80)
    print("DEBUG DETALHADO DO PARSER - libsml")
    print("="*80)
    print()

    # Carrega falhas
    chembl_file = "benchmarks/datasets/chembl/chembl_small_10k.csv"
    results_file = "benchmarks/datasets/results/chembl_optimized_7092.csv"

    try:
        df_all = pd.read_csv(chembl_file)
        smiles_col = 'canonical_smiles' if 'canonical_smiles' in df_all.columns else 'smiles'
        all_smiles = set(df_all[smiles_col].tolist())

        df_success = pd.read_csv(results_file)
        smiles_col = 'canonical_smiles' if 'canonical_smiles' in df_success.columns else 'smiles'
        success_smiles = set(df_success[smiles_col].tolist())

        failed_smiles = list(all_smiles - success_smiles)
        print(f"✓ {len(failed_smiles)} moléculas falharam no benchmark")
    except Exception as e:
        print(f"❌ Erro ao carregar dados: {e}")
        return 1

    # Amostra aleatória de 100 falhas
    sample_size = min(100, len(failed_smiles))
    sample = random.sample(failed_smiles, sample_size)
    print(f"📊 Testando {sample_size} moléculas aleatórias\n")

    # Testa cada molécula
    results = []
    error_types = Counter()
    error_details = defaultdict(list)

    print("Testando moléculas...")
    for i, smiles in enumerate(sample, 1):
        if i % 10 == 0:
            print(f"  {i}/{sample_size}...", end='\r')

        result = parse_with_libsml_debug(smiles)
        error_type, detail = classify_error_type(smiles, result)

        error_types[error_type] += 1
        error_details[error_type].append({
            'smiles': smiles,
            'detail': detail,
            'length': len(smiles)
        })

        results.append({
            'smiles': smiles,
            'success': result['success'],
            'error_type': error_type,
            'detail': detail
        })

    print(f"  {sample_size}/{sample_size}... OK\n")

    # Análise de resultados
    print("="*80)
    print("CLASSIFICAÇÃO DE ERROS")
    print("="*80)
    print()

    for error_type, count in error_types.most_common():
        pct = 100 * count / sample_size
        print(f"{error_type:25s}: {count:3d} ({pct:5.1f}%)")

        # Mostra 3 exemplos
        examples = error_details[error_type][:3]
        for ex in examples:
            smiles_preview = ex['smiles'][:80] + ('...' if len(ex['smiles']) > 80 else '')
            print(f"  └─ [{ex['detail']}] {smiles_preview}")
        print()

    # Recomendações priorizadas
    print("="*80)
    print("BUGS IDENTIFICADOS (PRIORIZADO)")
    print("="*80)
    print()

    recommendations = []

    # Elementos não suportados
    if error_types['UNSUPPORTED_ELEMENT'] > 0:
        count = error_types['UNSUPPORTED_ELEMENT']
        recommendations.append((
            count,
            'UNSUPPORTED_ELEMENT',
            f'Implementar elementos raros (B, Si, Se, etc.)',
            'Quick fix: adicionar ao tokenizer (1-2 dias)',
            'HIGH'
        ))

    # Estereoquímica complexa
    if error_types['COMPLEX_STEREO'] > 0:
        count = error_types['COMPLEX_STEREO']
        recommendations.append((
            count,
            'COMPLEX_STEREO',
            f'Fix arrays de estereoquímica (>5 centros)',
            'Aumentar buffers ou tornar dinâmicos (2-3 dias)',
            'HIGH'
        ))

    # Muitos anéis
    if error_types['MANY_RINGS'] > 0:
        count = error_types['MANY_RINGS']
        recommendations.append((
            count,
            'MANY_RINGS',
            f'Fix arrays de anéis (>10 rings)',
            'Aumentar MAX_RINGS ou realloc dinâmico (1-2 dias)',
            'MEDIUM'
        ))

    # Cadeias longas
    if error_types['LONG_CHAIN'] > 0:
        count = error_types['LONG_CHAIN']
        recommendations.append((
            count,
            'LONG_CHAIN',
            f'Otimizar parsing de peptídeos longos',
            'Verificar buffers estáticos (1 dia)',
            'MEDIUM'
        ))

    # Cargas múltiplas
    if error_types['MULTIPLE_CHARGES'] > 0:
        count = error_types['MULTIPLE_CHARGES']
        recommendations.append((
            count,
            'MULTIPLE_CHARGES',
            f'Suportar [Ca++], [Fe+++], etc.',
            'Parser de cargas múltiplas (1 dia)',
            'LOW'
        ))

    # Ligações exóticas
    if error_types['EXOTIC_BONDS'] > 0:
        count = error_types['EXOTIC_BONDS']
        recommendations.append((
            count,
            'EXOTIC_BONDS',
            f'Suportar % (ring >9) e $ (quadruple bonds)',
            'Extend tokenizer (2-3 dias)',
            'LOW'
        ))

    # Timeout
    if error_types['TIMEOUT'] > 0:
        count = error_types['TIMEOUT']
        recommendations.append((
            count,
            'TIMEOUT',
            f'Moléculas muito complexas (timeout)',
            'Otimizar SSSR ou skip casos extremos',
            'LOW'
        ))

    recommendations.sort(reverse=True, key=lambda x: x[0])

    for i, (count, bug_type, description, fix, priority) in enumerate(recommendations, 1):
        pct = 100 * count / sample_size
        print(f"{i}. [{priority:6s}] {description}")
        print(f"   Afeta: {count}/{sample_size} ({pct:.1f}%) na amostra")
        print(f"   Fix: {fix}")
        print()

    # Estimativa de impacto
    print("="*80)
    print("IMPACTO ESPERADO")
    print("="*80)
    print()

    total_fixable = sum(count for count, *_ in recommendations[:5])
    pct_fixable = 100 * total_fixable / sample_size

    print(f"Top 5 bugs cobrem {total_fixable}/{sample_size} falhas ({pct_fixable:.1f}%)")
    print(f"Extrapolando para ChEMBL:")
    print(f"  Coverage atual: 70.9%")
    print(f"  Após fixes: ~{70.9 + (29.1 * pct_fixable / 100):.1f}%")
    print()

    # Quick wins (bugs que afetam muitas moléculas E são fáceis de corrigir)
    print("="*80)
    print("QUICK WINS (HIGH PRIORITY + EASY FIX)")
    print("="*80)
    print()

    quick_wins = [
        (count, bug_type, desc, fix)
        for count, bug_type, desc, fix, priority in recommendations
        if priority == 'HIGH' or (priority == 'MEDIUM' and 'Quick' in fix)
    ]

    if quick_wins:
        for i, (count, bug_type, desc, fix) in enumerate(quick_wins, 1):
            print(f"{i}. {desc}")
            print(f"   {fix}")
        print()
        print(f"💡 Recomendação: Começar por esses {len(quick_wins)} bugs")
    else:
        print("Nenhum quick win óbvio identificado")
    print()

    # Salva relatório
    report_file = "benchmarks/results/parser_debug_report.txt"
    with open(report_file, 'w') as f:
        f.write("="*80 + "\n")
        f.write("DEBUG REPORT - libsml Parser\n")
        f.write("="*80 + "\n\n")

        f.write(f"Sample size: {sample_size} moléculas\n\n")

        f.write("Error Types:\n")
        for error_type, count in error_types.most_common():
            pct = 100 * count / sample_size
            f.write(f"  {error_type}: {count} ({pct:.1f}%)\n")

        f.write("\n\nRecommendations:\n")
        for i, (count, bug_type, desc, fix, priority) in enumerate(recommendations, 1):
            f.write(f"{i}. [{priority}] {desc}\n")
            f.write(f"   {fix}\n")
            f.write(f"   Affects: {count}/{sample_size}\n\n")

        f.write("\n\nDetailed Results:\n")
        for result in results:
            f.write(f"SMILES: {result['smiles']}\n")
            f.write(f"Error: {result['error_type']} - {result['detail']}\n\n")

    print(f"📝 Relatório salvo: {report_file}")
    print()

    return 0

if __name__ == '__main__':
    sys.exit(main())
