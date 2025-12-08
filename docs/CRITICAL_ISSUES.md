# Critical Issues - libsml Implementation

**Data**: 8 de dezembro de 2025  
**Prioridade**: 🔴 BLOQUEANTE  
**Status**: Esqueleto não funcional

---

## 🚨 Issue #1: Tokenizer Inexistente

**Labels**: `bug`, `critical`, `parser`, `blocker`  
**Milestone**: MVP v0.1  
**Estimate**: 3 dias

### Problema

Parser atual faz loop character-by-character **sem DFA**:

```c
// src/libsml.h:170
for (size_t i = 0; i < len; i++) {
    char c = smiles[i];
    // ❌ Não reconhece Cl, Br, [nH]
}
```

**Impacto**:
- ❌ **Elementos multi-caractere não parseados**: `Cl` → `C` + erro `l`
- ❌ **Brackets ignorados**: `[NH4+]` → erro de parsing
- ❌ **Aromatic atoms**: `c`, `n`, `o` não reconhecidos

### Exemplo Falha

```c
// Input: CCl  (cloroetano)
// Expected: C-Cl (2 átomos, 1 ligação)
// Actual: C + ERRO "Unknown symbol: l"
```

### Solução Proposta

Implementar **DFA tabular**:

```c
typedef enum {
    STATE_START,
    STATE_ORGANIC,    // C, N, O
    STATE_AROMATIC,   // c, n, o
    STATE_BR,         // B, Br
    STATE_CL,         // C, Cl
    STATE_BRACKET,    // [...]
    STATE_RING,       // 1-9, %10
    STATE_BOND        // -, =, #
} TokenizerState;

typedef struct {
    TokenizerState state;
    char next_char;
    TokenizerState next_state;
    TokenType emit;
} Transition;

// Tabela de 200 transições (estado × char)
static const Transition TRANSITIONS[] = {
    {STATE_START, 'C', STATE_CL, TOK_NONE},
    {STATE_CL, 'l', STATE_START, TOK_ATOM_CL},
    {STATE_CL, '\0', STATE_START, TOK_ATOM_C},
    // ... 197 mais
};
```

**Vantagens**:
- ✅ Extensível (adicionar `Se`, `Si` é 2 linhas)
- ✅ Testável (unit test por transição)
- ✅ Performático (branch prediction amigável)

### Acceptance Criteria

- [ ] Parseia `Cl`, `Br` corretamente
- [ ] Parseia `[NH4+]`, `[C@@H]` (bracket atoms)
- [ ] Parseia `c1ccccc1` (aromatic benzeno)
- [ ] Unit tests: 20 casos (elementos, brackets, aromatic)

---

## 🚨 Issue #2: Parser Sem Estrutura

**Labels**: `bug`, `critical`, `parser`, `blocker`  
**Milestone**: MVP v0.1  
**Estimate**: 5 dias

### Problema

Não há implementação de **Shunting Yard** ou **recursive descent**:

```c
// src/libsml.h:180
// ❌ Nenhum tratamento de branches ()
// ❌ Nenhum tratamento de ring closures 1-9
// ❌ Stack de parsing não existe
```

**Impacto**:
- ❌ **Branches ignorados**: `CC(C)C` → erro
- ❌ **Rings ignorados**: `c1ccccc1` → erro
- ❌ **Apenas cadeias lineares**: `CCC` funciona, resto não

### Exemplo Falha

```c
// Input: CC(C)C  (isobutano)
// Expected: 
//     C
//    / \
//   C   C
//    \
//     C
// Actual: ERRO "Unexpected character: ("
```

### Solução Proposta

Implementar **recursive descent parser**:

```c
// Gramática SMILES (LL(1)):
// molecule := chain
// chain := atom (bond atom | branch)*
// branch := '(' chain ')'
// atom := organic | bracket | aromatic
// bond := '-' | '=' | '#' | ':'

typedef struct {
    Token* tokens;
    size_t pos;
    size_t len;
    MolGraph* graph;
    int* ring_pending;  // Hash table de ring closures
} Parser;

int parse_molecule(Parser* p) {
    return parse_chain(p, 0);  // Start com átomo 0
}

int parse_chain(Parser* p, int parent_atom) {
    int atom = parse_atom(p);
    if (atom < 0) return -1;
    
    // Adicionar aresta parent → atom
    add_edge(p->graph, parent_atom, atom);
    
    while (p->pos < p->len) {
        if (peek(p) == TOK_BRANCH_OPEN) {
            // Recursão: branch
            consume(p);
            parse_chain(p, atom);  // Continua de 'atom'
            expect(p, TOK_BRANCH_CLOSE);
        } else if (is_ring(peek(p))) {
            // Ring closure: adicionar aresta futura
            int ring_id = consume(p).value;
            handle_ring(p, atom, ring_id);
        } else if (is_bond(peek(p))) {
            // Próximo átomo com ligação explícita
            BondType bond = consume(p).bond_type;
            int next = parse_atom(p);
            add_edge_typed(p->graph, atom, next, bond);
            atom = next;
        } else {
            break;
        }
    }
    return atom;
}
```

**Vantagens**:
- ✅ **Simples de debugar** (callstack = parse tree)
- ✅ **Gramática LL(1)** (sem backtracking)
- ✅ **Profundidade ilimitada** (recursão nativa)

### Acceptance Criteria

- [ ] Parseia `CC(C)C` corretamente (isobutano)
- [ ] Parseia `CC(C)(C)C` (neopentano)
- [ ] Parseia `c1ccccc1` (benzeno com ring)
- [ ] Parseia `C1CC1` (ciclopropano)
- [ ] Unit tests: 15 casos (branches, rings, combinados)

---

## 🚨 Issue #3: CSR Não Populado

**Labels**: `bug`, `critical`, `graph`, `blocker`  
**Milestone**: MVP v0.1  
**Estimate**: 2 dias

### Problema

Arrays de CSR são **alocados mas nunca preenchidos**:

```c
// src/libsml.h:150
mol->row_ptr = calloc(capacity + 1, sizeof(int));
mol->col_indices = calloc(capacity * 4, sizeof(int));
mol->bond_types = calloc(capacity * 4, sizeof(char));

// ❌ Nunca escritos! Sempre zeros.
```

**Impacto**:
- ❌ **Grafo resultante tem 0 arestas** sempre
- ❌ `smiles_get_bond()` sempre retorna `-1`
- ❌ Memória desperdiçada (alocada mas vazia)

### Exemplo Falha

```c
MolGraph mol;
smiles_parse("CC", &mol);  // Etano (2 átomos, 1 ligação)

// Expected:
printf("%d\n", mol.num_edges);  // 2 (bidirectional)

// Actual:
printf("%d\n", mol.num_edges);  // 0 (!)
```

### Solução Proposta

**Construção direta em CSR** (sem lista intermediária):

```c
// Algoritmo:
// 1. First pass: contar graus de cada átomo
int degrees[MAX_ATOMS] = {0};
for (Edge e : parsed_edges) {
    degrees[e.from]++;
    degrees[e.to]++;
}

// 2. Prefix sum: transformar em offsets
mol->row_ptr[0] = 0;
for (int i = 0; i < num_atoms; i++) {
    mol->row_ptr[i+1] = mol->row_ptr[i] + degrees[i];
}

// 3. Second pass: inserir arestas
int write_pos[MAX_ATOMS];
memcpy(write_pos, mol->row_ptr, num_atoms * sizeof(int));

for (Edge e : parsed_edges) {
    // Aresta from → to
    int pos = write_pos[e.from]++;
    mol->col_indices[pos] = e.to;
    mol->bond_types[pos] = e.type;
    
    // Aresta to → from (bidirectional)
    pos = write_pos[e.to]++;
    mol->col_indices[pos] = e.from;
    mol->bond_types[pos] = e.type;
}
```

**Complexidade**:
- Tempo: O(V + E) - linear
- Espaço: O(V) temporário para `write_pos[]`

### Acceptance Criteria

- [ ] `smiles_parse("CC", &mol)` → `mol.num_edges == 2`
- [ ] `smiles_get_bond(&mol, 0, 1)` → `BOND_SINGLE`
- [ ] Grafo bidirecionado: `bond(0,1) == bond(1,0)`
- [ ] Unit tests: 10 casos (cadeias, anéis, branches)

---

## 🚨 Issue #4: Testes Insuficientes

**Labels**: `testing`, `critical`, `quality`  
**Milestone**: MVP v0.1  
**Estimate**: 2 dias

### Problema

Apenas **3 testes triviais** existem:

```c
// tests/test_basic.c
assert(smiles_parse("C", &mol) == 0);    // 1 átomo
assert(smiles_parse("CC", &mol) == 0);   // 2 átomos
assert(smiles_parse("CCC", &mol) == 0);  // 3 átomos
```

**Impacto**:
- ❌ **Edge cases não cobertos**: strings vazias, NULL pointers
- ❌ **Error cases não testados**: sintaxe inválida, memória insuficiente
- ❌ **Datasets reais não integrados**: Tox21, DrugBank

### Solução Proposta

**4 níveis de testes**:

#### 1. Unit Tests (30 casos)

```c
// tests/test_tokenizer.c
test_organic_atoms();      // C, N, O, S, P
test_multi_char();         // Cl, Br, Si
test_brackets();           // [NH4+], [C@@H]
test_aromatic();           // c, n, o
test_bonds();              // -, =, #
test_rings();              // 1-9, %10-%99

// tests/test_parser.c
test_linear_chains();      // CCC, CCCC
test_branches();           // CC(C)C, CC(C)(C)C
test_rings();              // c1ccccc1, C1CC1
test_complex();            // CC(=O)O (ácido acético)

// tests/test_graph.c
test_csr_population();     // Verificar row_ptr, col_indices
test_bidirectional();      // bond(i,j) == bond(j,i)
test_memory();             // Sem leaks (valgrind)
```

#### 2. Integration Tests (100 moléculas)

```bash
# tests/data/tox21_subset.smi
c1ccccc1
CC(=O)O
CCO
# ... 97 mais
```

```c
// tests/test_integration.c
void test_tox21_subset() {
    FILE* f = fopen("data/tox21_subset.smi", "r");
    char line[256];
    int success = 0;
    
    while (fgets(line, sizeof(line), f)) {
        MolGraph mol;
        if (smiles_parse(line, &mol) == 0) {
            success++;
            smiles_free(&mol);
        }
    }
    
    assert(success == 100);  // 100% sucesso
}
```

#### 3. Error Handling Tests (20 casos)

```c
// tests/test_errors.c
test_null_pointer();       // smiles_parse(NULL, &mol) → erro
test_empty_string();       // smiles_parse("", &mol) → erro
test_invalid_syntax();     // "C(" → erro (parêntese não fechado)
test_invalid_element();    // "CXY" → erro (elemento desconhecido)
test_ring_mismatch();      // "C1CC" → erro (ring não fechado)
```

#### 4. Benchmark Tests (profiling)

```c
// tests/benchmark.c
#include <time.h>

void bench_linear_chains() {
    clock_t start = clock();
    for (int i = 0; i < 100000; i++) {
        MolGraph mol;
        smiles_parse("CCCCCCCCCC", &mol);  // 10 carbonos
        smiles_free(&mol);
    }
    clock_t end = clock();
    double ms = (end - start) * 1000.0 / CLOCKS_PER_SEC;
    printf("Throughput: %.0f mol/s\n", 100000 / (ms / 1000));
}
```

### Acceptance Criteria

- [ ] 30 unit tests (tokenizer, parser, graph)
- [ ] 100 integration tests (Tox21 subset)
- [ ] 20 error handling tests
- [ ] 3 benchmark tests (throughput baseline)
- [ ] CI: `make test` roda todos + valgrind

---

## 📊 Priorização

| Issue | Prioridade | Bloqueante | Estimate | Ordem |
|-------|------------|------------|----------|-------|
| #1 Tokenizer | 🔴 CRITICAL | ✅ SIM | 3 dias | **1º** |
| #2 Parser | 🔴 CRITICAL | ✅ SIM | 5 dias | **2º** |
| #3 CSR | 🔴 CRITICAL | ✅ SIM | 2 dias | **3º** |
| #4 Tests | 🟠 HIGH | ⚠️ PARCIAL | 2 dias | **4º** |

**Total estimate**: 12 dias úteis (~2.5 semanas)

---

## 🎯 Definition of Done (MVP v0.1)

- [ ] **Issue #1 resolvida**: Tokenizer DFA funcional
- [ ] **Issue #2 resolvida**: Parser recursive descent funcional
- [ ] **Issue #3 resolvida**: CSR populado corretamente
- [ ] **Issue #4 resolvida**: 153 testes passando (30 unit + 100 integration + 20 error + 3 bench)
- [ ] **CI green**: `make test` + valgrind sem erros
- [ ] **Benchmark baseline**: Throughput medido (mol/s/core)
- [ ] **Documentação atualizada**: README com exemplos reais

---

## 📝 Como Contribuir

### Trabalhando em uma Issue

1. **Self-assign** a issue
2. Criar branch: `git checkout -b fix/issue-N-tokenizer`
3. Implementar + unit tests
4. Rodar CI local: `make test && make valgrind`
5. PR: "Fixes #N: Implementa tokenizer DFA"

### Reporting Novos Issues

Template:
```markdown
## Problema
[Descrição clara do bug]

## Reprodução
[Código mínimo que falha]

## Comportamento Esperado
[O que deveria acontecer]

## Comportamento Atual
[O que acontece]

## Solução Proposta (opcional)
[Sugestão de fix]
```

---

**Issues críticas bloqueiam todo progresso. Prioridade máxima para resolução.**
