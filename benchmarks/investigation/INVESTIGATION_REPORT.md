# RELATÓRIO DE INVESTIGAÇÃO: Coverage 71.2% - Por que 28.8% falham?

**Data:** 2025-12-12
**Objetivo:** Investigar e corrigir moléculas que RDKit aceita mas libsml rejeita
**Status Atual:** 71.2% coverage (objetivo: >90%)

---

## SUMÁRIO EXECUTIVO

### Comparação RDKit vs libsml (Tox21, 7.831 moléculas)

| Métrica | RDKit | libsml | Diferença |
|---------|-------|--------|-----------|
| **Coverage SEM validação** | 100.0% | 92.1% | -7.9pp |
| **Coverage COM validação** | 99.9% | 71.2% | **-28.7pp** |
| **Moléculas rejeitadas** | 8 (0.1%) | 2.257 (28.8%) | **+2.249 moléculas** |

**CONCLUSÃO:** libsml está rejeitando **2.249 moléculas válidas** que RDKit aceita.

---

## BUGS CORRIGIDOS NESTA SESSÃO

### 1. `graph->num_atoms` não era setado ✅ CORRIGIDO
- **Linha:** `include/smiles.h:1270`
- **Impacto:** Testes unitários falhavam
- **Fix:** Adicionar `graph->num_atoms = num_atoms`

### 2. Ligações aromáticas contavam valência 2 ✅ CORRIGIDO
- **Linha:** `include/smiles.h:1940-1946`
- **Impacto:** Benzeno e aromáticos falhavam
- **Fix:** Aromático agora conta valência 1 (não 2)

### 3. Halogênios em aromáticos com ligação aromática ✅ CORRIGIDO
- **Linhas:** `include/smiles.h:1392-1405, 1636-1649`
- **Impacto:** `c1c(Cl)` tinha Cl com ligação aromática
- **Fix:** Verificar tipo de átomo antes de inferir aromatic bond

### 4. Flag `is_aromatic` não era setado ✅ CORRIGIDO
- **Linha:** `include/smiles.h:2096-2101`
- **Impacto:** Validação assumia TUDO não-aromático
- **Fix:** Setar flag durante parsing baseado em lowercase

---

## ANÁLISE DE FALHAS RESTANTES (28.8%)

### Estatísticas por Tipo de Átomo

| Átomo | Total | Falhas | Taxa de Falha |
|-------|-------|--------|---------------|
| **I (Iodo)** | 193 | 167 | **86.5%** 🔴 |
| **Cl (Cloro)** | 2.095 | 1.250 | **59.7%** 🔴 |
| **Br (Bromo)** | 368 | 206 | **56.0%** 🔴 |
| **F (Flúor)** | 1.327 | 494 | **37.2%** 🟡 |
| **N (Nitrogênio)** | 8.745 | 2.452 | **28.0%** 🟡 |
| C (Carbono) | 96.500 | 19.329 | 20.0% |
| O (Oxigênio) | 19.365 | 3.590 | 18.5% |
| S (Enxofre) | 1.608 | 244 | 15.2% |
| P (Fósforo) | 254 | 43 | 16.9% |

**PADRÃO CRÍTICO:** Halogênios (I, Cl, Br, F) têm taxa de falha MUITO ALTA.

---

## HIPÓTESES PARA AS FALHAS

### Hipótese 1: Validação de Halogênios Está Muito Restritiva ⚠️

**Observação:** Halogênios em anéis aromáticos substituídos falham.

**Exemplo:**
```
Oc1c(Cl)c(Cl)c(Cl)c(Cl)c1Cl  (Pentachlorophenol)
```

**Possível causa:** Mesmo após corrigir ligações aromáticas → simples, algo mais está errado.

**Teste necessário:**
- Verificar se Cl/Br/I em anéis têm valência correta
- Comparar com RDKit para moléculas específicas

### Hipótese 2: Grupos Nitro `[N+](=O)[O-]` em Anéis Aromáticos 🔴

**Observação:** Moléculas com grupos nitro em aromáticos falham.

**Exemplos:**
```
O=[N+]([O-])c1ccccc1  (Nitrobenzene)
Nc1ccc([N+](=O)[O-])cc1N  (Diaminonitrobenzene)
```

**Teste realizado:**
- O nitrogênio `[N+]` está OK (valência 4 = 3 + 1 charge)
- Outros átomos individuais estão OK
- MAS a molécula INTEIRA falha

**Possível causa:** Problema na validação global, não nos átomos individuais.

### Hipótese 3: Validação Inline Durante Parsing é Diferente da Final

**Observação:** `smiles_parse_ex()` com `SMILES_PARSE_VALIDATE_VALENCE` faz validação inline (durante parsing) E validação final.

**Código relevante:**
```c
// Linha 1639-1655: Validação INLINE durante parsing
if (flags & SMILES_PARSE_VALIDATE_VALENCE) {
    // ... calcula valência ...
    if (valence1 > valence_limits[...] || valence2 > valence_limits[...]) {
        error = true;
        break;
    }
}

// Linha 1734: Validação FINAL após construir grafo
if ((flags & SMILES_PARSE_VALIDATE_VALENCE) && !smiles_validate_valence(graph)) {
    smiles_graph_free(graph);
    graph = NULL;
    error = true;
}
```

**Problema potencial:**
- Validação inline usa `MAX_VALENCE_AROMATIC` vs `MAX_VALENCE`
- Validação final usa `get_standard_valence()` com flag aromático
- Podem estar **INCONSISTENTES**!

### Hipótese 4: Hidrogênios Implícitos Mal Calculados ⚠️

**Observação:** Átomos sem H explícito têm `hydrogen_count = 0`.

**Possível problema:**
- Halogênios em anéis sem H explícito
- Validação não está inferindo H corretos
- RDKit infere automaticamente, libsml não

---

## TESTES ESPECÍFICOS REALIZADOS

### Teste 1: Nitro Groups
```c
// test_nitro.c
[N+](=O)[O-]  → PASS ✅
O=[N+]([O-])c1ccccc1  → FAIL ❌ (mas N individual está OK!)
```

**Conclusão:** Problema não é no grupo nitro em si.

### Teste 2: Benzeno
```c
// test_aromatic_flag.c
c1ccccc1  → PASS ✅ (após corrigir is_aromatic flag)
```

**Conclusão:** Aromáticos simples funcionam.

### Teste 3: Clorobenzeno
```c
// test_chloro.c
Oc1c(Cl)c(Cl)c(Cl)c(Cl)c1Cl  → FAIL ❌
```

**Conclusão:** Halogênios em aromáticos substituídos têm problema.

---

## AÇÕES RECOMENDADAS (Prioridade Alta)

### 1. Investigar Validação Inline vs Final 🔴 CRÍTICO

**O que fazer:**
- Comparar `MAX_VALENCE` vs `MAX_VALENCE_AROMATIC`
- Verificar se validação inline e final são consistentes
- Considerar REMOVER validação inline (deixar só a final)

**Razão:** Validação dupla pode causar rejeições inconsistentes.

### 2. Debugar Moléculas Específicas com Halogênios 🔴 CRÍTICO

**Passo a passo:**
1. Pegar 10 moléculas com Cl/Br/I que RDKit aceita e libsml rejeita
2. Printar valência átomo por átomo
3. Comparar com expectativa
4. Identificar qual átomo específico excede valência

**Script sugerido:**
```bash
./benchmarks/investigation/analyze_failures | grep -A 5 "Cl\|Br\|I"
```

### 3. Verificar Hidrogênios Implícitos 🟡 IMPORTANTE

**O que verificar:**
- Átomos com `hydrogen_count = 0` são corretos?
- RDKit infere H automaticamente, libsml também?
- Comparar inferência de H para halogênios

### 4. Testar Grupos Funcionais Comuns 🟡 IMPORTANTE

**Grupos a testar:**
- Grupos nitro: `[N+](=O)[O-]`
- Grupos sulfonila: `S(=O)(=O)`
- Grupos carboxila: `C(=O)O`
- Ácidos: `C(=O)[O-]`

---

## DADOS TÉCNICOS

### Performance Atual

```
Level                    Throughput      Latency     Coverage
-----------------------------------------------------------------
Syntax Only              1.447.811 mol/s  0.69 µs    92.1%
+ Valence                1.318.479 mol/s  0.76 µs    71.2%  ⚠️
+ SSSR                     993.713 mol/s  1.01 µs    71.2%
Full Validation            955.860 mol/s  1.05 µs    71.2%
```

**Overhead de validação:** 34.0% (vs RDKit 82.7%) ✅ BOM

**Coverage:** 71.2% (vs RDKit 99.9%) ❌ RUIM

### Moléculas que PASSAM Após Correções

✅ Benzeno: `c1ccccc1`
✅ Tolueno: `CCc1cccc(C)c1`
✅ Naftaleno: `c1ccc2ccccc2c1`
✅ Amônio: `[NH4+]`
✅ Sulfona: `CS(=O)(=O)C`
✅ Nitro simples: `[N+](=O)[O-]`

### Moléculas que AINDA FALHAM

❌ Nitrobenzeno: `O=[N+]([O-])c1ccccc1`
❌ Pentachlorophenol: `Oc1c(Cl)c(Cl)c(Cl)c(Cl)c1Cl`
❌ Iodo-compostos: `O=C(O)Cc1cc(I)c(Oc2ccc(O)c(I)c2)c(I)c1`
❌ Diaminonitrobenzeno: `Nc1ccc([N+](=O)[O-])cc1N`

---

## PRÓXIMOS PASSOS

### Imediato (próximas horas):

1. ✅ Criar relatório de investigação (este arquivo)
2. ⏳ Debugar validação inline vs final
3. ⏳ Testar 20 moléculas específicas com halogênios
4. ⏳ Identificar padrão exato de falhas

### Curto prazo (próximos dias):

1. Corrigir validação para aceitar moléculas válidas
2. Atingir >90% coverage (objetivo mínimo)
3. Documentar decisões de design (por que rejeitamos X?)
4. Comparar molécula por molécula com RDKit

### Médio prazo (antes da defesa):

1. Coverage >95% (ideal: 99% como RDKit)
2. Validar com ChEMBL (2M+ moléculas)
3. Benchmark comparativo rigoroso
4. Publicar resultados na wiki

---

## FILOSOFIA DE VALIDAÇÃO

### Abordagens Possíveis:

**1. Permissiva (como RDKit):**
- Aceita quase tudo (99.9% coverage)
- Tenta "corrigir" moléculas questionáveis
- Filosofia: "aceitar tudo, sanitizar depois"

**2. Restritiva (atual libsml):**
- Rejeita moléculas suspeitas (71.2% coverage)
- Fail fast, fail loud
- Filosofia: "se parece errado, rejeita"

**3. Configurável (RECOMENDADO):**
- Flags para controlar nível de restrição
- `SMILES_PARSE_STRICT` vs `SMILES_PARSE_PERMISSIVE`
- Usuário decide trade-off

### Decisão para libsml:

**Objetivo:** Coverage >90% com validação CORRETA (não apenas permissiva).

**Critério:** Aceitar moléculas que são:
1. Quimicamente válidas (segundo VSEPR e regras orgânicas)
2. Aceitas por RDKit E Indigo E OpenBabel
3. Aparecem em datasets reais (PubChem, ChEMBL)

**Rejeitar apenas:**
1. Sintaxe inválida
2. Valência REALMENTE impossível (não apenas incomum)
3. Estruturas malformadas

---

**FIM DO RELATÓRIO**

**Próxima ação:** Debugar validação inline vs final para identificar inconsistências.
