# Sprint 2: Investigação Profunda das Falhas - UNKNOWN (67%)

**Data:** 2025-12-10
**Status:** Em investigação ativa
**Objetivo:** Descobrir causas reais dos erros classificados como "UNKNOWN"

---

## Contexto

Após completar Sprint 1 (halogênios F, Cl, Br, I), temos:
- **Coverage atual**: 70.9% (7,092/10,000)
- **Falhas restantes**: 2,908 moléculas
- **67% classificados como "UNKNOWN"** = causa não identificada ainda

---

## Análise de Padrões nos UNKNOWN

### Padrões Identificados (análise manual de 50 casos UNKNOWN):

#### 1. **Estereoquímica E/Z não implementada** (~30% dos UNKNOWN)
```
/C(F)=C/   - Ligação dupla com configuração
/C=C/      - Trans 
\C=C/      - Cis
```

**Exemplos do report:**
```
C#Cc1ccc(/C(F)=C/c2ccc(F)c([C@@]3(C)N=C(N)S[C@@]4(C(=O)N(C)C)C[C@H]43)c2)nc1
O=C(/C=C/c1cc(Br)c(O)c(Br)c1)CC(=O)/C=C/c1cc(Br)c(O)c(Br)c1
CC(C)=CCC/C(C)=C/COc1ccc(CCO)cc1
```

**Diagnóstico:**
- Tokenizer reconhece `/` e `\`
- Parser NÃO processa corretamente
- Falta implementação de `SmilesStereoBond`

**Fix estimado:** 2-3 dias
**Impacto:** +15-20% coverage (20% de 67% = 13.4%)

---

#### 2. **Compostos aromáticos complexos** (~20% dos UNKNOWN)
```
c1ccccc1  - Benzeno aromático (minúscula)
c:1:c:c:c:c:c:1 - Aromático explícito com bonds
```

**Exemplos suspeitos:**
```
O/N=C(\NCc1cccnc1)c1ccnc(Oc2cc(Cl)ccc2Cl)c1
CC(C)C1Oc2c(-c3cn(C)c(=O)c4[nH]ccc34)cc(S(=O)(=O)C(C)C)cc2N(C)C1=O
Cc1nc(Nc2cnccn2)cc(C2CCN(CCO)C2)n1
```

**Hipóteses:**
1. Parser não trata átomos aromáticos minúsculos corretamente?
2. Problemas com anéis aromáticos fusionados?
3. Falta de inferência de aromaticidade?

**Teste necessário:**
```bash
echo "c1ccccc1" | ./benchmark_stdin  # Benzeno simples
echo "c1ccc2ccccc2c1" | ./benchmark_stdin  # Naftaleno
```

---

#### 3. **Íons e cargas não-padrão** (~15% dos UNKNOWN)
```
[NH4+]     - Carga positiva simples (implementado?)
[Ca++]     - Carga dupla (NÃO implementado)
[C-]#[N+]  - Múltiplas cargas na mesma molécula
```

**Exemplos:**
```
COc1ccc(-c2c[n+](CC(=O)c3ccccc3)c3n2CCCCC3)cc1
[C-]#[N+]c1ccnc2ccc(Cc3cc(C(=O)NCc4cc5c(Cl)c[nH]c5cc4F)ccn3)cc12
```

**Status atual:**
- `[NH4+]` funciona
- `[Ca++]` NÃO funciona (erro: MULTIPLE_CHARGES)
- Parser de carga assume 1 caractere de carga

---

#### 4. **Grupos funcionais especiais** (~10% dos UNKNOWN)
```
C(=O)O     - Ácido carboxílico
S(=O)(=O)  - Sulfonil
P(=O)(O)O  - Fosfonato
```

**Exemplos:**
```
CN(C)S(=O)(=O)c1ccc(Nc2nn(C3(CC#N)CCOCC3)c3cc[nH]c(=O)c23)cc1
CCCCCCCC/C=C/CCCCCCCC1CCC(COP(=O)(O)O)C1  # Fosfonato
```

**Suspeita:** Parser não lida bem com múltiplos `=` consecutivos?

---

#### 5. **Anéis complexos e fusionados** (~10% dos UNKNOWN)
```
c1ccc2c(c1)cccc2  - Naftaleno
c1ccc2c3ccccc3ccc2c1  - Antraceno
```

**Exemplos:**
```
C[C@@H]1O[C@@H](n2c3ccccc3c3c4c(c5c6ccccc6[nH]c5c32)C(=O)NC4=O)[C@H](O)[C@H](O)[C@H]1O
Nc1nc2cc3c(cc2cc1C(=O)NCCc1c[nH]c2ccccc12)OCCO3
```

**Problema:** Arrays de ring closures podem estar estourando mesmo com <10 anéis devido a overlaps?

---

#### 6. **Outros padrões** (~15%)
- Cadeias muito longas (peptídeos)
- Estruturas 3D implícitas
- Radicais/biradicals
- Tautômeros

---

## Plano de Testes Sistemático

### Teste 1: Estereoquímica E/Z
```bash
# Criar test_stereo_ez.c
cat > tests/test_stereo_ez.c << 'EOF'
#include "../include/smiles.h"
#include <stdio.h>
#include <assert.h>

void test_trans_bond() {
    // Trans: /C=C/
    SmilesMolecule mol;
    assert(smiles_parse("F/C=C/F", &mol) == 0);
    printf("OK Trans bond parsed\n");
}

void test_cis_bond() {
    // Cis: /C=C\
    SmilesMolecule mol;
    assert(smiles_parse("F/C=C\\F", &mol) == 0);
    printf("OK Cis bond parsed\n");
}

int main() {
    test_trans_bond();
    test_cis_bond();
    printf("\nOK All E/Z stereochemistry tests passed!\n");
    return 0;
}
EOF
```

### Teste 2: Aromáticos
```bash
cat > tests/test_aromatic.c << 'EOF'
#include "../include/smiles.h"
#include <stdio.h>
#include <assert.h>

void test_benzene() {
    SmilesMolecule mol;
    assert(smiles_parse("c1ccccc1", &mol) == 0);
    printf("OK Benzene parsed (6 atoms)\n");
}

void test_naphthalene() {
    SmilesMolecule mol;
    assert(smiles_parse("c1ccc2ccccc2c1", &mol) == 0);
    printf("OK Naphthalene parsed (10 atoms)\n");
}

void test_pyridine() {
    SmilesMolecule mol;
    assert(smiles_parse("c1ccncc1", &mol) == 0);
    printf("OK Pyridine parsed\n");
}

int main() {
    test_benzene();
    test_naphthalene();
    test_pyridine();
    printf("\nOK All aromatic tests passed!\n");
    return 0;
}
EOF
```

### Teste 3: Cargas Múltiplas
```bash
cat > tests/test_charges.c << 'EOF'
#include "../include/smiles.h"
#include <stdio.h>
#include <assert.h>

void test_single_charge() {
    SmilesMolecule mol;
    assert(smiles_parse("[NH4+]", &mol) == 0);
    printf("OK Single charge parsed\n");
}

void test_double_charge() {
    SmilesMolecule mol;
    int result = smiles_parse("[Ca++]", &mol);
    printf("  [Ca++] result: %d\n", result);
    // Esperado: falha no momento
}

void test_triple_charge() {
    SmilesMolecule mol;
    int result = smiles_parse("[Fe+++]", &mol);
    printf("  [Fe+++] result: %d\n", result);
    // Esperado: falha no momento
}

int main() {
    test_single_charge();
    test_double_charge();
    test_triple_charge();
    printf("\nTeste de cargas múltiplas concluído\n");
    return 0;
}
EOF
```

---

## Resultados dos Testes (2025-12-10)

### OK O que JÁ funciona:
```bash
OK c1ccccc1                    # Benzeno aromático
OK c1ccc2ccccc2c1              # Naftaleno (anéis fusionados)
OK c1ccncc1                    # Piridina (heteroaromático)
OK CN(C)S(=O)(=O)c1ccccc1      # Sulfonil
OK CCP(=O)(O)O                 # Fosfonato
OK [NH4+]                      # Carga simples formato +/-
```

### FAIL O que NÃO funciona (bugs confirmados):
```bash
FAIL F/C=C/F                     # Estereoquímica E/Z com /
FAIL F/C=C\F                     # Estereoquímica E/Z com \
FAIL C/C=C/C                     # Qualquer uso de / ou \ em bonds
FAIL [Ca++]                      # Carga múltipla formato ++/--
FAIL [Ca+2]                      # Carga múltipla formato numérico
```

### [META] Prioridade Confirmada:
**Sprint 2A: Estereoquímica E/Z** é o maior gargalo!
- **30% dos UNKNOWN** = estereoquímica E/Z
- **Impacto estimado:** +13-15% coverage (70.9% → 84-86%)
- **Complexidade:** Média (2-3 dias)

---

## Próximos Passos

### Imediato (hoje):
1. OK Compilar e rodar testes básicos
2. OK Identificar qual teste falha primeiro
3. OK Priorizar fix baseado em impacto
4. [WIP] **Investigar onde parser quebra com `/` e `\`**

### Sprint 2A: Estereoquímica E/Z (2-3 dias)
- [ ] Implementar `SmilesStereoBond` enum
- [ ] Parser reconhecer `/` e `\` corretamente
- [ ] Armazenar configuração E/Z no grafo
- [ ] Testes unitários completos
- **Impacto:** +13-15% coverage

### Sprint 2B: Aromáticos (1-2 dias)
- [ ] Investigar se átomos minúsculos funcionam
- [ ] Fix para anéis aromáticos fusionados
- [ ] Kekulização básica (converter aromático → Kekule)
- **Impacto:** +10-13% coverage

### Sprint 2C: Cargas Múltiplas (1 dia)
- [ ] Parser aceitar `++`, `+++`, `--`, `---`
- [ ] Converter para inteiro (-3, -2, -1, 0, +1, +2, +3)
- **Impacto:** +2-3% coverage

---

## Meta de Coverage

| Sprint | Fix | Coverage Antes | Coverage Depois | Δ |
|--------|-----|----------------|-----------------|---|
| Sprint 1 | Halogênios | 70.9% | 72-75% | +1-4% |
| Sprint 2A | E/Z Stereo | 72-75% | 85-88% | +13-15% |
| Sprint 2B | Aromáticos | 85-88% | 95-98% | +10-13% |
| Sprint 2C | Cargas | 95-98% | 97-100% | +2-3% |

**Meta final:** >95% de coverage no ChEMBL 10k

---

## Ferramentas de Debug

### Script para testar SMILES individual:
```bash
#!/bin/bash
# test_smiles.sh
SMILES="$1"
echo "$SMILES" | ./benchmarks/build/benchmark_stdin_batch 2>&1
```

### Wrapper Python para batch testing:
```python
#!/usr/bin/env python3
import subprocess
import sys

def test_smiles(smiles):
    proc = subprocess.run(
        ['./benchmarks/build/benchmark_stdin_batch'],
        input=smiles,
        capture_output=True,
        text=True
    )
    return proc.returncode == 0

if __name__ == '__main__':
    test_cases = [
        "c1ccccc1",           # Benzeno
        "F/C=C/F",            # Trans
        "F/C=C\\F",           # Cis
        "[Ca++]",             # Carga dupla
        "c1ccc2ccccc2c1",     # Naftaleno
    ]
    
    for smiles in test_cases:
        success = test_smiles(smiles)
        status = "OK" if success else "FAIL"
        print(f"{status} {smiles}")
```

---

## Conclusão

A maioria dos erros "UNKNOWN" (67%) são provavelmente:
- 30% = Estereoquímica E/Z não implementada
- 20% = Aromáticos complexos
- 15% = Cargas múltiplas
- 10% = Grupos funcionais com múltiplos `=`
- 10% = Anéis fusionados complexos
- 15% = Outros

**Foco Sprint 2:** Estereoquímica E/Z → maior impacto (+13-15% coverage)
