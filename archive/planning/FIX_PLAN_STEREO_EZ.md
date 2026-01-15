# Fix: Estereoquímica E/Z (Directional Bonds)

**Problema:** Parser não reconhece `/` e `\` para configuração E/Z de ligações duplas.

**Impacto:** ~30% dos erros UNKNOWN = +13-15% coverage estimado

---

## Análise Técnica

### SMILES Estereoquímica E/Z:
```
F/C=C/F    # Trans (E) - ambos / na mesma direção
F/C=C\F    # Cis (Z) - / e \ em direções opostas
```

### Especificação OpenSMILES:
- `/` = bond "up" (para cima)
- `\` = bond "down" (para baixo)
- Usado **antes** de ligação dupla para indicar geometria

### Estrutura Atual:
```c
typedef enum {
    SMILES_TOKEN_BOND_SINGLE,     /* - */
    SMILES_TOKEN_BOND_DOUBLE,     /* = */
    SMILES_TOKEN_BOND_TRIPLE,     /* # */
    SMILES_TOKEN_BOND_AROMATIC,   /* : */
    // FALTAM: / e \
} SmilesTokenType;

typedef enum {
    SMILES_BOND_SINGLE = 1,
    SMILES_BOND_DOUBLE = 2,
    SMILES_BOND_TRIPLE = 3,
    SMILES_BOND_AROMATIC = 4
    // FALTAM: tipos de stereo bond
} SmilesBondType;
```

---

## Plano de Implementação

### Etapa 1: Adicionar Tokens (15 min)
```c
// include/smiles.h - linha ~40
typedef enum {
    SMILES_TOKEN_ATOM_ORGANIC,
    SMILES_TOKEN_ATOM_BRACKET,
    SMILES_TOKEN_BOND_SINGLE,     /* - */
    SMILES_TOKEN_BOND_DOUBLE,     /* = */
    SMILES_TOKEN_BOND_TRIPLE,     /* # */
    SMILES_TOKEN_BOND_AROMATIC,   /* : */
    SMILES_TOKEN_BOND_UP,         /* / NOVO */
    SMILES_TOKEN_BOND_DOWN,       /* \ NOVO */
    SMILES_TOKEN_BRANCH_OPEN,
    SMILES_TOKEN_BRANCH_CLOSE,
    SMILES_TOKEN_RING_CLOSURE,
    SMILES_TOKEN_EOF,
    SMILES_TOKEN_ERROR
} SmilesTokenType;
```

### Etapa 2: Adicionar ao Tokenizer (30 min)
Localizar função de tokenização (buscar por `case '#':`):

```c
// Adicionar casos novos:
case '/':
    token->type = SMILES_TOKEN_BOND_UP;
    token->start = *pos;
    token->length = 1;
    (*pos)++;
    return 0;

case '\\':  // Backslash precisa escape
    token->type = SMILES_TOKEN_BOND_DOWN;
    token->start = *pos;
    token->length = 1;
    (*pos)++;
    return 0;
```

### Etapa 3: Estrutura de Dados para Stereo (1 hora)
```c
typedef enum {
    SMILES_STEREO_BOND_NONE = 0,   /* Sem estereoquímica */
    SMILES_STEREO_BOND_UP = 1,     /* / */
    SMILES_STEREO_BOND_DOWN = 2,   /* \ */
    SMILES_STEREO_BOND_CIS = 3,    /* Cis (Z) - calculado */
    SMILES_STEREO_BOND_TRANS = 4   /* Trans (E) - calculado */
} SmilesBondStereo;

// Adicionar campo em SmilesEdge:
typedef struct {
    uint16_t target;
    uint8_t bond_type;
    uint8_t bond_stereo;  // NOVO
} SmilesEdge;
```

### Etapa 4: Parser Logic (2-3 horas)
```c
// No parser, quando encontrar BOND_UP ou BOND_DOWN:
if (token.type == SMILES_TOKEN_BOND_UP) {
    pending_bond_stereo = SMILES_STEREO_BOND_UP;
}
else if (token.type == SMILES_TOKEN_BOND_DOWN) {
    pending_bond_stereo = SMILES_STEREO_BOND_DOWN;
}

// Ao criar edge:
edge.bond_stereo = pending_bond_stereo;
pending_bond_stereo = SMILES_STEREO_BOND_NONE;  // Reset
```

### Etapa 5: Validação E/Z (complexo - opcional Sprint 2)
```c
// Após parsing completo, validar geometria:
// - Bond UP + Bond UP = TRANS
// - Bond UP + Bond DOWN = CIS
// Isso requer análise do contexto da ligação dupla
```

### Etapa 6: Testes (1 hora)
```c
// tests/test_stereo_ez.c
void test_trans() {
    SmilesMolecule mol;
    assert(smiles_parse("F/C=C/F", &mol) == 0);
    // Verificar bonds tem stereo correto
}

void test_cis() {
    SmilesMolecule mol;
    assert(smiles_parse("F/C=C\\F", &mol) == 0);
}

void test_complex() {
    // ChEMBL real case:
    SmilesMolecule mol;
    assert(smiles_parse("C#Cc1ccc(/C(F)=C/c2ccc(F)c(...)c2)nc1", &mol) == 0);
}
```

---

## Estimativa de Tempo

| Etapa | Tempo | Complexidade |
|-------|-------|--------------|
| 1. Tokens | 15 min | Trivial |
| 2. Tokenizer | 30 min | Fácil |
| 3. Estrutura | 1h | Médio |
| 4. Parser Logic | 2-3h | Médio |
| 5. Validação E/Z | 4-6h | Complexo (opcional) |
| 6. Testes | 1h | Fácil |
| **Total Mínimo** | **~5 horas** | MVP funcional |
| **Total Completo** | **~11 horas** | Com validação |

---

## MVP vs Full Implementation

### MVP (5 horas):
OK Tokenizar `/` e `\`  
OK Parser aceita tokens  
OK Armazena informação no grafo  
FAIL Não valida se geometria é válida  
FAIL Não calcula Cis/Trans

**Resultado:** Parser NÃO falha, mas não valida química.  
**Coverage:** +13-15% (nosso objetivo!)

### Full (11 horas):
OK Tudo acima  
OK Valida geometria E/Z  
OK Calcula Cis/Trans  
OK Detecta inconsistências

**Resultado:** Parser valida química completa.  
**Coverage:** +13-15% (mesmo impacto)

---

## Decisão: MVP Primeiro

**Justificativa:**
1. Objetivo é **parsing**, não validação química completa
2. RDKit já faz validação; podemos usar como oracle
3. +13-15% coverage com 5h vs 11h
4. Validação E/Z pode ser Sprint 3 se necessário

---

## Arquivos a Modificar

```
include/smiles.h:
  - Linha ~40: Adicionar SMILES_TOKEN_BOND_UP, SMILES_TOKEN_BOND_DOWN
  - Linha ~130: Adicionar SmilesBondStereo enum
  - Linha ~200: Adicionar campo bond_stereo em SmilesEdge
  - Linha ~4000: Tokenizer - adicionar cases '/' e '\\'
  - Linha ~1300: Parser - processar BOND_UP/DOWN tokens
```

---

## Validação de Sucesso

```bash
# Testes passam:
echo "F/C=C/F" | ./benchmark_stdin     # Trans
echo "F/C=C\\F" | ./benchmark_stdin    # Cis

# ChEMBL real cases:
grep -F '/C=' datasets/chembl_10k.csv | head -100 | ./benchmark_stdin_batch

# Antes: ~30% falham
# Depois: ~0% falham
```

---

## Próximos Passos

1. OK **Commit atual** (Sprint 1 + Investigation)
2. [WIP] **Implementar MVP** (~5 horas)
3. OK **Testar com ChEMBL**
4. [METRICAS] **Medir impacto real** (esperado +13-15%)
5. [ACAO] **Sprint 2B**: Próxima prioridade (aromáticos ou cargas)
