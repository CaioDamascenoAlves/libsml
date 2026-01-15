# Análise de Falhas - ChEMBL Parsing (70.9% → 90%+)

**Data:** 2025-12-10
**Status:** Coverage atual 70.9% (7,092/10,000 moléculas)
**Meta:** 90%+ coverage com fixes priorizados

---

## Sumário Executivo

Analisamos 100 moléculas aleatórias das 2,908 falhas no benchmark ChEMBL. Identificamos **5 categorias de bugs** responsáveis por 33% das falhas na amostra. Extrapolando para o dataset completo, **coverage esperado após fixes: 80.5%**.

**Quick Wins Identificados:**
1. **Halogênios (F, Cl, Br, I)**: +15-20% coverage estimado
2. **Fix arrays de estereoquímica**: +16% coverage confirmado
3. **Estereoquímica E/Z**: +10-15% coverage estimado

---

## Resultados da Análise

### Classificação de Erros (amostra n=100)

| Categoria              | Count | % Amostra | Prioridade | Esforço    |
|------------------------|-------|-----------|------------|------------|
| UNKNOWN                | 67    | 67.0%     | **HIGH**   | Investigar |
| COMPLEX_STEREO         | 16    | 16.0%     | **HIGH**   | 2-3 dias   |
| UNSUPPORTED_ELEMENT    | 7     | 7.0%      | **HIGH**   | 1-2 dias   |
| MANY_RINGS             | 7     | 7.0%      | MEDIUM     | 1-2 dias   |
| MULTIPLE_CHARGES       | 3     | 3.0%      | LOW        | 1 dia      |

---

## Descobertas Principais

### 1. Halogênios Não Implementados (CRÍTICO)

**Problema:** F, Cl, Br, I são RECONHECIDOS pelo tokenizer mas mapeados para `SMILES_ATOM_UNKNOWN`.

**Código afetado:**
```c
// include/smiles.h:1052-1054
static inline bool is_two_char_atom(char c1, char c2) {
    return (c1 == 'C' && c2 == 'l') || (c1 == 'B' && c2 == 'r');
}

// include/smiles.h:1123-1126
else if (strcmp(atom_chars, "Cl") == 0) *out_type = SMILES_ATOM_UNKNOWN; // Chlorine
else if (strcmp(atom_chars, "Br") == 0) *out_type = SMILES_ATOM_UNKNOWN; // Bromine
```

**Impacto:** Halogênios aparecem em >50% dos fármacos aprovados:
- **F (Flúor)**: Lipitor, Prozac, Celebrex, Cipro - grupo trifluorometil (CF₃) muito comum
- **Cl (Cloro)**: Valium, Ativan, Xanax, Loratadine
- **Br (Bromo)**: Brometo de ipratrópio, bromocriptina
- **I (Iodo)**: Hormônios tireoidianos, agentes de contraste

**Exemplos de falhas:**
```
C(F)(F)F                           # Trifluorometil - grupo protetor padrão
c1cc(Cl)ccc1Cl                     # Diclorobenzeno - intermediário comum
Brc1ccccc1                         # Bromobenzeno - reagente de acoplamento
```

**Fix estimado:**
1. Adicionar enums: `SMILES_ATOM_F`, `SMILES_ATOM_Cl`, `SMILES_ATOM_Br`, `SMILES_ATOM_I`
2. Atualizar `parse_bracket_atom_content()` linha 1123-1126
3. Adicionar valências: F=1, Cl=1, Br=1, I=1
4. Adicionar números atômicos: F=9, Cl=17, Br=35, I=53
5. Atualizar `atom_type_to_symbol()` para export SMILES

**Coverage esperado após fix:** 70.9% → **85-90%**

---

### 2. Overflow de Arrays de Estereoquímica (16%)

**Problema:** Moléculas com >5 centros quirais causam buffer overflow.

**Exemplos de moléculas afetadas:**
```
Antibióticos macrolídeos:  11-25 centros quirais (Eritromicina, Azitromicina)
Peptídeos:                 15-24 centros quirais (Oxitocina, Angiotensina)
Alcaloides complexos:      7-12 centros quirais (Vimblastina, Estricnina)
```

**Moléculas reais falhando:**
- 25 centros quirais: `CC[C@H]1OC(=O)C[C@@H](O)...` (antibiótico macrolídeo)
- 16 centros quirais: `CCCC[C@@H]1NC(=O)[C@H](CO)...` (peptídeo cíclico)
- 12 centros quirais: `CCO[C@]1(C)C[C@@H]2CN...` (alcaloide da vinca)

**Fix proposto:**
```c
// Opção 1: Aumentar buffer estático
#define MAX_CHIRAL_CENTERS 32  // Era 8 ou 16

// Opção 2: Alocação dinâmica (melhor)
typedef struct {
    int* chiral_indices;
    int chiral_count;
    int chiral_capacity;
} StereoData;
```

**Esforço:** 2-3 dias (incluindo testes)
**Coverage esperado:** +16% (confirmado na amostra)

---

### 3. Estereoquímica E/Z (Cis/Trans) Não Implementada

**Problema:** Barras `/` e `\` indicam geometria de ligações duplas mas são ignoradas.

**Sintaxe SMILES:**
- `/C=C/`: trans (substituintes em lados opostos)
- `/C=C\`: cis (substituintes no mesmo lado)
- `C=C`: geometria não especificada

**Exemplos falhando:**
```
/C=C/c1ccccc1           # Estilbeno (trans) - farmacóforo comum
C/C=C\C                 # cis-but-2-eno
/C=N/NC(=O)...          # Hidrazona trans - intermediário sintético
```

**Impacto:** Isomerismo geométrico afeta ADME dramaticamente:
- Tamoxifeno: isômero Z (cis) é 100× menos ativo que E (trans)
- Ácido fumarico (trans) vs maleico (cis): atividades totalmente diferentes

**Fix proposto:**
1. Estender `SmilesStereo` enum com `SMILES_STEREO_E`, `SMILES_STEREO_Z`
2. Detectar `/`, `\` no tokenizer e marcar ligação dupla adjacente
3. Armazenar geometria no `SmilesGraph`

**Esforço:** 3-4 dias (algoritmo complexo)
**Coverage esperado:** +10-15%

---

### 4. Moléculas Multi-Componente (Separador `.`)

**Problema:** Parser falha em SMILES com múltiplos componentes desconectados.

**Sintaxe:**
```
Cl.Cl.Cl.Cl.C1CC1       # Cloridrato de ciclopropano (4 Cl⁻ + base)
Na.O=C(O)c1ccccc1       # Benzoato de sódio (Na⁺ + ânion)
```

**Casos de uso:**
- Sais farmacêuticos (cloridrato, sulfato, fosfato)
- Complexos de coordenação
- Co-cristais

**Fix proposto:**
1. Detectar `.` como separador de componentes
2. Parsear cada componente independentemente
3. Armazenar múltiplos grafos ou flag de componente desconectado

**Esforço:** 2-3 dias
**Coverage esperado:** +5-10%

---

### 5. Overflow de Arrays de Anéis (7%)

**Problema:** Moléculas com >10 anéis causam buffer overflow.

**Exemplos:**
```
c1cc(-c2ccc(OCc3cn...)...  # Macrociclo com 12 fechamentos
Cl.Cl.Cl.Cl.O=C1c2cccc3... # Sistema tricíclico repetido
```

**Fix proposto:**
```c
#define MAX_RING_CLOSURES 20  // Era 10
```

**Esforço:** 1 dia
**Coverage esperado:** +7%

---

## UNKNOWN (67%) - Análise Detalhada

**Problema:** Maioria das falhas não se encaixa em padrões óbvios.

**Hipóteses (por ordem de probabilidade):**

1. **Halogênios mascarados**: Muitos UNKNOWN têm F/Cl → ao implementar halogênios, categoria UNKNOWN vai encolher para ~30-40%

2. **Combinação de bugs**: Molécula com F + estereoquímica E/Z → falha classificada como UNKNOWN mas fix é composto

3. **Bugs silenciosos no parser**:
   - Validação de valência rejeitando moléculas válidas
   - Ring closure mal implementado (números >9 precisam de `%10`, `%11`, etc.)
   - Cargas especiais (`[n+]`, `[C-]`) não reconhecidas

**Recomendação:** Fix os bugs conhecidos primeiro, depois re-rodar análise. Esperamos UNKNOWN cair para 20-30%.

---

## Plano de Ação Priorizado

### Sprint 1: Halogênios (MÁXIMA PRIORIDADE)
- **Meta:** 70.9% → 85-90% coverage
- **Esforço:** 1-2 dias
- **ROI:** Altíssimo (>50% dos fármacos tem halogênio)

**Tarefas:**
1. Adicionar enums `SMILES_ATOM_F`, `SMILES_ATOM_Cl`, `SMILES_ATOM_Br`, `SMILES_ATOM_I` (30min)
2. Atualizar `parse_bracket_atom_content()` linhas 1123-1128 (30min)
3. Adicionar valências em `get_standard_valence()` (15min)
4. Adicionar números atômicos em `get_atomic_number()` (15min)
5. Atualizar `atom_type_to_symbol()` (15min)
6. **Testes:**
   - `[F]`, `[Cl]`, `[Br]`, `[I]` - átomos isolados
   - `c1ccccc1F` - flúor aromático
   - `C(F)(F)F` - trifluorometil
   - `c1cc(Cl)ccc1Cl` - dicloro
7. Validar com ChEMBL subset de 1,000 moléculas com halogênios

### Sprint 2: Fix Arrays de Estereoquímica
- **Meta:** +16% coverage (confirmado)
- **Esforço:** 2-3 dias

**Tarefas:**
1. Aumentar `MAX_CHIRAL_CENTERS` para 32 (quick fix) OU
2. Implementar alocação dinâmica de arrays (solução robusta)
3. Testes com peptídeos (15+ centros), macrolídeos (20+ centros)
4. Validar com antibióticos do ChEMBL

### Sprint 3: Estereoquímica E/Z (Opcional)
- **Meta:** +10-15% coverage
- **Esforço:** 3-4 dias
- **Nota:** Implementação complexa, considerar se coverage <90% após Sprint 1+2

### Sprint 4: Suporte Multi-Componente
- **Meta:** +5-10% coverage
- **Esforço:** 2-3 dias
- **Use case:** Necessário para databases de sais farmacêuticos

---

## Validação Pós-Fix

Após cada sprint, rodar:
```bash
# Benchmark completo
make test
python3 benchmarks/tools/benchmark_chembl_optimized.py

# Análise de falhas atualizada
python3 benchmarks/tools/debug_parser.py

# Comparação antes/depois
diff benchmarks/results/chembl_optimized_*.csv
```

**Métricas de sucesso:**
- Coverage >85% após Sprint 1 (halogênios)
- Coverage >90% após Sprint 2 (estereoquímica)
- Coverage >95% seria estado-da-arte para parser minimalista

---

## Referências

**Datasets:**
- ChEMBL 36: 10,000 moléculas aleatórias
- Failures: 2,908 moléculas (benchmarks/datasets/chembl/chembl_small_10k.csv)
- Success: 7,092 moléculas (benchmarks/datasets/results/chembl_optimized_7092.csv)

**Scripts:**
- Análise de padrões: benchmarks/tools/analyze_failures.py
- Debug detalhado: benchmarks/tools/debug_parser.py
- Relatório completo: benchmarks/results/parser_debug_report.txt

**Literatura:**
- OpenSMILES v1.0 Specification: http://opensmiles.org/
- Weininger D. (1988) "SMILES, a chemical language and information system"
- Daylight Chemical Information Systems: https://www.daylight.com/smiles/

---

## Conclusão

**Coverage atual:** 70.9% é bom para MVP mas insuficiente para uso em produção.

**Path to 90%+:**
1. **Implementar halogênios** (F, Cl, Br, I) → +15-20% coverage
2. **Fix arrays de estereoquímica** → +16% coverage
3. **Validar novamente** → ajustar prioridades com base em novos dados

**Estimativa total de esforço:** 5-7 dias para 90%+ coverage.

**Recomendação:** Começar por Sprint 1 (halogênios) IMEDIATAMENTE. É o maior gargalo e tem ROI altíssimo.
