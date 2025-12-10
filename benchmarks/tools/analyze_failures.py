#!/usr/bin/env python3
"""
Analisa falhas de parsing no ChEMBL para identificar padrões.
Objetivo: Descobrir EXATAMENTE por que 30% das moléculas falharam.
"""

import pandas as pd
import sys
from collections import Counter
import re
from rdkit import Chem

def analyze_smiles_patterns(smiles_list):
    """Extrai padrões de SMILES que podem causar falhas"""
    patterns = {
        'rare_elements': [],
        'complex_stereo': [],
        'exotic_bonds': [],
        'long_chains': [],
        'many_rings': [],
        'charges': [],
        'isotopes': [],
        'unknown': []
    }

    rare_elements = {'Se', 'As', 'Te', 'Ge', 'Hg', 'Sb', 'Si', 'B', 'Sn', 'Pb', 'Bi'}

    for smiles in smiles_list:
        # Elementos raros
        for elem in rare_elements:
            if elem in smiles:
                patterns['rare_elements'].append((smiles, elem))
                break

        # Estereoquímica complexa (múltiplos centros)
        stereo_count = smiles.count('@')
        if stereo_count > 2:
            patterns['complex_stereo'].append((smiles, stereo_count))

        # Ligações exóticas (não =, #, -, :)
        if '$' in smiles or '%' in smiles:
            patterns['exotic_bonds'].append(smiles)

        # Cadeias muito longas
        if len(smiles) > 200:
            patterns['long_chains'].append((smiles, len(smiles)))

        # Muitos anéis
        ring_count = sum(c.isdigit() for c in smiles)
        if ring_count > 10:
            patterns['many_rings'].append((smiles, ring_count))

        # Cargas múltiplas
        charge_count = smiles.count('+') + smiles.count('-')
        if charge_count > 3:
            patterns['charges'].append((smiles, charge_count))

        # Isótopos
        if '[' in smiles and any(c.isdigit() for c in smiles.split('[')[1].split(']')[0] if ']' in smiles):
            if smiles.count('[') > 0:
                patterns['isotopes'].append(smiles)

    return patterns

def main():
    # Carrega dataset ChEMBL
    chembl_file = "benchmarks/datasets/chembl/chembl_small_10k.csv"
    results_file = "benchmarks/datasets/results/chembl_optimized_7092.csv"

    print("="*80)
    print("ANÁLISE DE FALHAS - ChEMBL 10k")
    print("="*80)

    # Carrega todos os SMILES
    try:
        df_all = pd.read_csv(chembl_file)
        smiles_col = 'canonical_smiles' if 'canonical_smiles' in df_all.columns else 'smiles'
        all_smiles = set(df_all[smiles_col].tolist())
        print(f"✓ {len(all_smiles)} moléculas no dataset ChEMBL")
    except Exception as e:
        print(f"❌ Erro ao carregar {chembl_file}: {e}")
        import traceback
        traceback.print_exc()
        return 1

    # Carrega sucessos
    try:
        df_success = pd.read_csv(results_file)
        smiles_col = 'canonical_smiles' if 'canonical_smiles' in df_success.columns else 'smiles'
        success_smiles = set(df_success[smiles_col].tolist())
        print(f"✓ {len(success_smiles)} moléculas parseadas com sucesso")
    except Exception as e:
        print(f"❌ Erro ao carregar {results_file}: {e}")
        import traceback
        traceback.print_exc()
        return 1

    # Calcula falhas
    failed_smiles = list(all_smiles - success_smiles)
    print(f"❌ {len(failed_smiles)} moléculas FALHARAM ({100*len(failed_smiles)/len(all_smiles):.1f}%)")
    print()

    # Analisa padrões
    print("="*80)
    print("ANÁLISE DE PADRÕES NAS FALHAS")
    print("="*80)

    patterns = analyze_smiles_patterns(failed_smiles)

    # Elementos raros
    if patterns['rare_elements']:
        elem_counter = Counter([elem for _, elem in patterns['rare_elements']])
        print(f"\n🔬 ELEMENTOS RAROS ({len(patterns['rare_elements'])} moléculas):")
        for elem, count in elem_counter.most_common():
            print(f"  {elem}: {count} moléculas ({100*count/len(failed_smiles):.1f}% das falhas)")
        print(f"\n  Exemplos:")
        for smiles, elem in patterns['rare_elements'][:5]:
            print(f"    [{elem}] {smiles[:80]}...")

    # Estereoquímica complexa
    if patterns['complex_stereo']:
        print(f"\n🔄 ESTEREOQUÍMICA COMPLEXA ({len(patterns['complex_stereo'])} moléculas):")
        avg_stereo = sum(count for _, count in patterns['complex_stereo']) / len(patterns['complex_stereo'])
        print(f"  Média de centros quirais: {avg_stereo:.1f}")
        print(f"  Exemplos:")
        for smiles, count in patterns['complex_stereo'][:3]:
            print(f"    [{count} centros] {smiles[:80]}...")

    # Ligações exóticas
    if patterns['exotic_bonds']:
        print(f"\n⚡ LIGAÇÕES EXÓTICAS ({len(patterns['exotic_bonds'])} moléculas):")
        print(f"  Exemplos:")
        for smiles in patterns['exotic_bonds'][:3]:
            print(f"    {smiles[:80]}...")

    # Cadeias longas
    if patterns['long_chains']:
        print(f"\n📏 CADEIAS MUITO LONGAS ({len(patterns['long_chains'])} moléculas):")
        avg_len = sum(length for _, length in patterns['long_chains']) / len(patterns['long_chains'])
        print(f"  Comprimento médio: {avg_len:.0f} caracteres")
        print(f"  Exemplos:")
        for smiles, length in sorted(patterns['long_chains'], key=lambda x: x[1], reverse=True)[:3]:
            print(f"    [{length} chars] {smiles[:80]}...")

    # Muitos anéis
    if patterns['many_rings']:
        print(f"\n🔗 MUITOS ANÉIS ({len(patterns['many_rings'])} moléculas):")
        avg_rings = sum(count for _, count in patterns['many_rings']) / len(patterns['many_rings'])
        print(f"  Média de anéis: {avg_rings:.1f}")

    # Cargas múltiplas
    if patterns['charges']:
        print(f"\n⚡ CARGAS MÚLTIPLAS ({len(patterns['charges'])} moléculas):")
        print(f"  Exemplos:")
        for smiles, count in patterns['charges'][:3]:
            print(f"    [{count} cargas] {smiles[:80]}...")

    # Isótopos
    if patterns['isotopes']:
        print(f"\n☢️  ISÓTOPOS ({len(patterns['isotopes'])} moléculas):")
        print(f"  (Deveria funcionar - investigar)")

    # Análise RDKit (validação)
    print(f"\n" + "="*80)
    print("VALIDAÇÃO COM RDKIT")
    print("="*80)

    rdkit_failures = 0
    for smiles in failed_smiles[:100]:  # Amostra
        mol = Chem.MolFromSmiles(smiles)
        if mol is None:
            rdkit_failures += 1

    print(f"RDKit também falha em {rdkit_failures}/100 amostras ({rdkit_failures}%)")
    print(f"Falhas exclusivas de libsml: ~{100-rdkit_failures}%")

    # Recomendações
    print(f"\n" + "="*80)
    print("RECOMENDAÇÕES PRIORIZADAS")
    print("="*80)

    total_patterns = sum(len(p) for p in patterns.values() if isinstance(p, list))

    recommendations = []
    if patterns['rare_elements']:
        pct = 100 * len(patterns['rare_elements']) / len(failed_smiles)
        recommendations.append((pct, f"Implementar elementos raros (Se, As, Te, etc.) - {pct:.1f}% das falhas"))

    if patterns['complex_stereo']:
        pct = 100 * len(patterns['complex_stereo']) / len(failed_smiles)
        recommendations.append((pct, f"Melhorar estereoquímica (multi-centros) - {pct:.1f}% das falhas"))

    if patterns['exotic_bonds']:
        pct = 100 * len(patterns['exotic_bonds']) / len(failed_smiles)
        recommendations.append((pct, f"Suportar ligações exóticas ($, %) - {pct:.1f}% das falhas"))

    if patterns['long_chains']:
        pct = 100 * len(patterns['long_chains']) / len(failed_smiles)
        recommendations.append((pct, f"Otimizar parsing de cadeias longas - {pct:.1f}% das falhas"))

    recommendations.sort(reverse=True)

    print()
    for i, (pct, rec) in enumerate(recommendations, 1):
        print(f"{i}. {rec}")

    print(f"\n📊 Coverage esperada após implementações:")
    covered = sum(pct for pct, _ in recommendations[:3])
    print(f"   Top 3 fixes: {70.9 + covered*.291:.1f}% → {70.9 + covered*.291:.1f}%")
    print(f"   (atual: 70.9%)")

    return 0

if __name__ == '__main__':
    sys.exit(main())
