# Percepção de Anéis Correta (SSSR + Ciclos Relevantes + URFs) — Plano de Implementação

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Substituir a base fundamental de ciclos (DFS) de `smiles_detect_rings` por uma SSSR correta e determinística, ciclos relevantes (Vismara) e Unique Ring Families (Kolodzik et al. 2012), migrar a aromaticidade e o menor anel para URFs, e validar com 0 divergências contra a RingDecomposerLib no ChEMBL 36.

**Architecture:** Tudo no core `include/smiles.h`, em uma seção "RING PERCEPTION" que substitui o código antigo. Pipeline: grafo simples → atalho acíclico → decomposição biconexa iterativa (Hopcroft–Tarjan) → por sistema de anéis: caminho trivial (ν = 1) ou BFS em duas passagens + famílias de Vismara + eliminação GF(2) com B< / B= + relação URF + union-find, espelhando a RingDecomposerLib → SSSR gulosa em ordem canônica (ranks WL inteiros) → `SmilesRingInfo` em um único bloco. Funções internas têm prefixo `smiles__ring_` e ligação externa (como `smiles__get_standard_valence`) para serem testáveis e não gerarem `-Wunused-function`.

**Tech Stack:** C99 header-only, GNU Make, ASan/UBSan, Valgrind, Python 3 + RDKit 2025.09.3 (somente oráculo de teste, `FindRingFamilies`), RingDecomposerLib (grafos de regressão, BSD-3).

**Spec:** `design/specs/2026-10-11-ring-perception-urf-design.md`

## Global Constraints

- ANSI C99, `-std=c99 -Wall -Wextra -pedantic`, zero warnings em gcc **e** clang (`make test EXTRA_CFLAGS=-Werror`); parâmetros vazios como `(void)`.
- Zero dependências de runtime; RDKit só em `benchmarks/ring_oracle/` (nunca chamado pela biblioteca); **nunca** usar `GetSSSR`/`GetSymmSSSR` como oráculo.
- Nenhum limite fixo de tamanho de anel, número de anéis ou tamanho de sistema; nenhuma recursão proporcional ao número de átomos.
- Toda alocação nova do código de anéis passa por `SMILES_MALLOC/SMILES_CALLOC/SMILES_REALLOC/SMILES_FREE` e é verificada; em falha, `smiles_detect_rings` retorna `false` com `ring_count = 0`, `ring_info = NULL`, sem vazamento.
- Determinismo: nenhuma decisão depende de ponteiros, de `qsort` instável ou de ponto flutuante; desempate final pelo índice do átomo.
- Thread-safety: nenhum estado global/estático mutável (o parser roda sob OpenMP).
- Funções públicas novas com Doxygen (`@brief`, `@param`, `@return`, `@complexity`).
- Toda suíte nova entra no alvo `test` **e** em `MEMCHECK_TESTS` do `Makefile`; teste que falha sai com status != 0.
- Desempenho **não** é medido neste plano (máquina ocupada); a Task 12 só marca números como pendentes.
- Commits: conventional commits com escopo, em inglês, terminando com `Co-Authored-By: Claude Opus 5.5 (1M context) <noreply@anthropic.com>`.

## Review Focus

- **Grafos com sistemas spiro/bridged mistos** (átomo em dois sistemas, sistemas ν=1 e ν≥2 na mesma molécula): `atom_min_ring` deve ser o mínimo entre sistemas e `atom_urfs` deve listar URFs de ambos. Coberto em Task 6 (espirodecano) e Task 8 (invariância no ChEMBL).
- **Átomos/ligações fora de anel em moléculas com anel**: `smiles_atom_smallest_ring = 0`, `smiles_bond_smallest_ring = 0` para pontes. Coberto em Task 6 (`CC1CC1`).
- **Entradas que o parser deveria rejeitar** (laço, ligação duplicada, fechamento de anel sem par): devem retornar `NULL`, nunca chegar à percepção de anéis. Coberto em Task 1.
- **Chamadas repetidas** de `smiles_detect_rings`/`smiles_detect_aromaticity` no mesmo grafo (idempotência, sem vazamento). Coberto em Task 6 (`test_idempotent`).
- **URF com número astronômico de ciclos relevantes**: `smiles_urf_cycle_count` retorna `INFINITY` em vez de valor errado; enumeração respeita `max_cycles`. Coberto em Task 7 (limite) e Task 9 (aromaticidade aproximada).

## Mapa de arquivos

| Arquivo | Responsabilidade |
|---|---|
| `include/smiles.h` | `SmilesRingInfo`, campo `ring_info`, API URF, códigos de erro novos, rejeição de multigrafo no parser, seção RING PERCEPTION (substitui a antiga), aromaticidade sobre ciclos relevantes |
| `include/smiles_i18n.h` | mensagens EN/PT-BR/ES dos códigos 205/206 |
| `tests/unit/ring_test_util.h` | helpers de teste (grafo por arestas, permutação, tabela de gabaritos, checagens) |
| `tests/unit/test_parser_multigraph.c` | Task 1 |
| `tests/unit/test_ring_internal.c` | Tasks 3–5 (ordenação, WL, decomposição, solver) |
| `tests/unit/test_rings.c` | Tasks 2, 6, 7 (API pública, tabela, enumeração) |
| `tests/unit/test_rings_rdl.c` + `tests/data/rdl/*.dimacs` + `tests/data/rdl/LICENSE` | Task 7 (26 grafos de regressão da RingDecomposerLib) |
| `tests/unit/test_rings_invariance.c` | Task 8 |
| `tests/unit/test_rings_alloc.c` | Task 8 (injeção de falha de alocação) |
| `tests/unit/test_rings_aromatic.c`, `tests/unit/test_rings_aromatic_cap.c` | Task 9 |
| `bindings/python/sml.py`, `gnn/training/extract_features.c` | Task 10 |
| `benchmarks/ring_oracle/{dump_rings.c,compare_rdl.py,chem_regression.py,README.md}` | Task 11 |
| `NOTICE`, `CHANGELOG.md`, `ROADMAP.md`, `README.md`, `benchmarks/CANONICAL_RESULTS.md`, `papers/thesis/chapters/algorithms_catalog.tex`, `papers/sbc_article/main.tex` | Task 12 |

---

### Task 1: Parser rejeita laço, ligação duplicada e fechamento de anel sem par

**Files:**
- Modify: `include/smiles.h` (enum `SmilesError` ~linha 113; ramo `SMILES_TOKEN_RING_CLOSURE` de `smiles_parse_internal` ~linha 1097; fim do laço de tokens ~linha 1128)
- Modify: `include/smiles_i18n.h` (três tabelas `ERROR_MESSAGES_*`)
- Create: `tests/unit/test_parser_multigraph.c`
- Modify: `Makefile` (alvo novo + listas)

**Interfaces:**
- Produces: `SMILES_ERR_DUPLICATE_BOND = 205`, `SMILES_ERR_SELF_BOND = 206`; o parser retorna `NULL` para `C11`, `C12CC12`, `C1=C1`, `C1CC`. (O parser não expõe o código de erro quando retorna `NULL` — lacuna pré-existente, fora do escopo; os códigos ficam disponíveis para `smiles_strerror`.)

- [ ] **Step 1: Teste que falha**

`tests/unit/test_parser_multigraph.c`:

```c
/* Parser rejects SMILES that would build a multigraph or leave a ring open
 * (OpenSMILES): self-bond, duplicate bond, unclosed ring-closure digit. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

static int failures = 0;

static void expect_rejected(const char* smi, const char* why) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    if (g != NULL) {
        failures++;
        printf("  [FAIL] %s accepted (%s)\n", smi, why);
        smiles_graph_free(g);
    } else {
        printf("  [OK] %s rejected (%s)\n", smi, why);
    }
}

static void expect_accepted(const char* smi) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
    if (g == NULL) {
        failures++;
        printf("  [FAIL] %s rejected\n", smi);
    } else {
        printf("  [OK] %s accepted\n", smi);
        smiles_graph_free(g);
    }
}

int main(void) {
    printf("=== Multigraph / unclosed-ring rejection ===\n");
    expect_rejected("C11", "self-bond");
    expect_rejected("C12CC12", "duplicate single bond via two closures");
    expect_rejected("C1=C1", "duplicate bond: chain bond plus closure");
    expect_rejected("C1CC", "unclosed ring");
    expect_rejected("C1CCC2", "unclosed ring");
    expect_accepted("C1CC1");
    expect_accepted("C1CC2CCC1C2");
    expect_accepted("C1.C1");             /* ring bond across a dot is legal */
    expect_accepted("c1ccccc1.Cl");
    return failures == 0 ? 0 : 1;
}
```

Adicionar ao `Makefile`, após o alvo `test-multifragment` (mesmo padrão dos demais):

```make
test-parser-multigraph:
	@echo "=== Building Parser Multigraph Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_parser_multigraph $(TEST_DIR)/test_parser_multigraph.c -lm
	@echo "=== Running Parser Multigraph Tests ==="
	@$(TEST_BUILD)/test_parser_multigraph
```

e acrescentar `test-parser-multigraph` ao fim da linha `test:` e `test_parser_multigraph` ao fim de `MEMCHECK_TESTS`.

- [ ] **Step 2: Ver falhar**

Run: `make test-parser-multigraph; echo "exit=$?"`
Expected: `[FAIL] C11 accepted`, `[FAIL] C12CC12 accepted`, `[FAIL] C1=C1 accepted`, `[FAIL] C1CC accepted`, `[FAIL] C1CCC2 accepted`; `exit=2`.

- [ ] **Step 3: Implementar**

Em `SmilesError`, após `SMILES_ERR_EMPTY_INPUT = 204,`:

```c
    SMILES_ERR_DUPLICATE_BOND = 205,
    SMILES_ERR_SELF_BOND = 206,
```

Em `smiles_parse_internal`, no ramo de fechamento, logo após `SmilesBondType bond = state.rings[ring_num].bond_type;`:

```c
                /* OpenSMILES forbids a ring bond from an atom to itself and a
                 * second bond between an already bonded pair (multigraph). */
                if (other_atom_idx == state.last_atom) {
                    error = true;
                    break;
                }
                bool duplicate_bond = false;
                for (int k = 0; k < state.num_edges; k++) {
                    if (state.edges[k].from == state.last_atom &&
                        state.edges[k].to == other_atom_idx) {
                        duplicate_bond = true;
                        break;
                    }
                }
                if (duplicate_bond) {
                    error = true;
                    break;
                }
```

Logo após o fim do `while (1) { ... }` (antes de `if (!error) {` que aloca o grafo):

```c
    /* A ring-closure digit that was opened but never closed is invalid. */
    if (!error) {
        for (int i = 0; i < 100; i++) {
            if (state.rings[i].atom_idx != -1) {
                error = true;
                break;
            }
        }
    }
```

Em `smiles_i18n.h`, após a entrada `SMILES_ERR_EMPTY_INPUT` de cada tabela:

```c
    [SMILES_ERR_DUPLICATE_BOND] = "Two bonds between the same pair of atoms",
    [SMILES_ERR_SELF_BOND] = "Ring closure bonds an atom to itself",
```
```c
    [SMILES_ERR_DUPLICATE_BOND] = "Duas ligações entre o mesmo par de átomos",
    [SMILES_ERR_SELF_BOND] = "Fechamento de anel liga um átomo a si mesmo",
```
```c
    [SMILES_ERR_DUPLICATE_BOND] = "Dos enlaces entre el mismo par de átomos",
    [SMILES_ERR_SELF_BOND] = "El cierre de anillo une un átomo consigo mismo",
```

- [ ] **Step 4: Ver passar e não regredir**

Run: `make test-parser-multigraph && make test > /tmp/t1.out 2>&1; echo "exit=$?"; tail -2 /tmp/t1.out`
Expected: todas as linhas `[OK]`, `exit=0`.

- [ ] **Step 5: Nenhuma molécula do ChEMBL passa a ser rejeitada (correção, não desempenho)**

Run:

```bash
cat > /tmp/count_parse.c <<'EOF'
#include <stdio.h>
#include <string.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
int main(void) {
    static char line[1 << 16];
    long ok = 0, bad = 0;
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n\t ")] = 0;
        if (!line[0]) continue;
        SmilesGraph* g = smiles_parse_ex(line, SMILES_PARSE_SYNTAX_ONLY);
        if (g) { ok++; smiles_graph_free(g); } else { bad++; }
    }
    printf("ok=%ld rejected=%ld\n", ok, bad);
    return 0;
}
EOF
gcc -std=c99 -O2 -Iinclude -o /tmp/count_parse /tmp/count_parse.c -lm && /tmp/count_parse < benchmarks/datasets/chembl/chembl_smiles_only.txt
```

Expected: `ok=2854815 rejected=0`. Se `rejected > 0`, **pare**: liste as moléculas e trate como achado para o mantenedor (pode ser SMILES inválido real no ChEMBL).

- [ ] **Step 6: Commit**

```bash
git add include/smiles.h include/smiles_i18n.h tests/unit/test_parser_multigraph.c Makefile
git commit -m "fix(parser): reject self-bonds, duplicate bonds and unclosed ring closures"
```

---

### Task 2: API de anéis, `SmilesRingInfo`, alocadores e correção do vazamento

**Files:**
- Modify: `include/smiles.h` (struct antes de `typedef struct SmilesGraph`; campo no fim de `SmilesGraph`; declarações após `smiles_detect_aromaticity`; macros após `#include <ctype.h>` da implementação; `smiles_graph_alloc_arena`; `smiles_graph_free`; acessores)
- Modify: `bindings/python/sml.py` (`_SmilesGraph._fields_`)
- Create: `tests/unit/ring_test_util.h`, `tests/unit/test_rings.c`
- Modify: `Makefile`

**Interfaces:**
- Produces: `SmilesRingInfo` (campos da spec 4.2 com a mudança registrada abaixo), `SmilesGraph.ring_info`, `SmilesCycleCallback`, e as funções `smiles_urf_count`, `smiles_urf_size`, `smiles_urf_atoms`, `smiles_urf_bonds`, `smiles_urf_cycle_count`, `smiles_atom_urfs`, `smiles_atom_smallest_ring`, `smiles_bond_smallest_ring`, `smiles_aromaticity_is_approximate`, `smiles_urf_enumerate_cycles` (declarada aqui, implementada na Task 7), e o helper estático `smiles__ring_clear(SmilesGraph*)`.
- Desvio registrado da spec 4.2: `atom_comp`/`atom_pi` foram substituídos por `num_systems`, `sys_edge_ptr`, `sys_edges`, `atom_rank`, e `rcf_desc` passa a ter 6 inteiros por família (`system, r, p, q, x, length`), porque um átomo spiro pertence a dois sistemas e um único `atom_comp` não o representa. `x = -1` família ímpar, `x = -2` sistema de um único ciclo. A spec declara o layout interno ("leia pelas funções de acesso").

- [ ] **Step 1: Helpers de teste e teste que falha**

`tests/unit/ring_test_util.h`:

```c
/* Shared helpers for the ring-perception suites. Include after
 * `#define SMILES_IMPLEMENTATION` + `#include "smiles.h"` (uses the
 * library's internal Edge, smiles_graph_alloc_arena and build_csr). */
#ifndef RING_TEST_UTIL_H
#define RING_TEST_UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int rt_failures = 0;

#define RT_CHECK(cond, ...)                                  \
    do {                                                     \
        if (!(cond)) {                                       \
            rt_failures++;                                   \
            printf("  [FAIL] ");                             \
            printf(__VA_ARGS__);                             \
            printf("\n");                                    \
        }                                                    \
    } while (0)

static int rt_cmp_int(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static bool rt_bonded(const SmilesGraph* g, int a, int b) {
    for (int e = g->row_ptr[a]; e < g->row_ptr[a + 1]; e++) {
        if (g->col_indices[e] == b) return true;
    }
    return false;
}

/* True if atoms[0..size) are distinct and consecutive atoms (with wrap) are bonded. */
static bool rt_is_ordered_cycle(const SmilesGraph* g, const int* atoms, int size) {
    if (size < 3) return false;
    for (int i = 0; i < size; i++) {
        for (int j = i + 1; j < size; j++) {
            if (atoms[i] == atoms[j]) return false;
        }
        if (!rt_bonded(g, atoms[i], atoms[(i + 1) % size])) return false;
    }
    return true;
}

/* Graph from an undirected edge list (0-based); every atom is aliphatic C. */
static SmilesGraph* rt_graph_from_edges(int n, int m, const int* eu, const int* ev) {
    Edge* edges = (Edge*)malloc((size_t)(2 * m + 1) * sizeof(Edge));
    for (int k = 0; k < m; k++) {
        edges[2 * k].from = eu[k];
        edges[2 * k].to = ev[k];
        edges[2 * k].bond_type = SMILES_BOND_SINGLE;
        edges[2 * k].stereo = SMILES_BOND_STEREO_NONE;
        edges[2 * k + 1].from = ev[k];
        edges[2 * k + 1].to = eu[k];
        edges[2 * k + 1].bond_type = SMILES_BOND_SINGLE;
        edges[2 * k + 1].stereo = SMILES_BOND_STEREO_NONE;
    }
    SmilesGraph* g = smiles_graph_alloc_arena(n, 2 * m, NULL);
    for (int i = 0; i < n; i++) {
        memset(&g->atoms[i], 0, sizeof(SmilesAtom));
        g->atoms[i].type = SMILES_ATOM_C;
    }
    build_csr(g, edges, 2 * m, n);
    free(edges);
    return g;
}

/* Copy of g with atom i renamed perm[i]; CSR rows are rebuilt, so the
 * neighbour order changes as well. */
static SmilesGraph* rt_permute(const SmilesGraph* g, const int* perm) {
    int n = g->num_atoms, m2 = g->num_edges, k = 0;
    Edge* edges = (Edge*)malloc((size_t)(m2 + 1) * sizeof(Edge));
    for (int u = n - 1; u >= 0; u--) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            edges[k].from = perm[u];
            edges[k].to = perm[g->col_indices[e]];
            edges[k].bond_type = g->bond_types[e];
            edges[k].stereo = g->bond_stereos[e];
            k++;
        }
    }
    SmilesGraph* h = smiles_graph_alloc_arena(n, m2, NULL);
    for (int u = 0; u < n; u++) h->atoms[perm[u]] = g->atoms[u];
    build_csr(h, edges, m2, n);
    free(edges);
    return h;
}

static unsigned rt_rand(unsigned* s) {
    *s = *s * 1103515245u + 12345u;
    return (*s >> 8) & 0xffffffu;
}

static void rt_shuffle(int* a, int n, unsigned* seed) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(rt_rand(seed) % (unsigned)(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

/* Ground truth (spec 8.1, reconfirmed 2026-10-11 with RDKit FindRingFamilies
 * and the Horton oracle): nu, total relevant cycles, URFs, sorted SSSR sizes. */
typedef struct {
    const char* name;
    const char* smiles;
    int nu, rc, urf;
    int sssr[32];
} RtCase;

static const RtCase RT_TABLE[] = {
    {"naphthalene", "c1ccc2ccccc2c1", 2, 2, 2, {6, 6}},
    {"anthracene", "c1ccc2cc3ccccc3cc2c1", 3, 3, 3, {6, 6, 6}},
    {"bicyclo[2.2.2]octane", "C1CC2CCC1CC2", 2, 3, 3, {6, 6}},
    {"adamantane", "C1C2CC3CC1CC(C2)C3", 3, 4, 4, {6, 6, 6}},
    {"twistane", "C1CC2CC3CC1C2CC3", 3, 4, 4, {5, 6, 6}},
    {"cubane", "C12C3C4C1C5C2C3C45", 5, 6, 6, {4, 4, 4, 4, 4}},
    {"[3]prismane", "C12C3C1C4C2C34", 4, 5, 5, {3, 3, 4, 4}},
    {"[5]prismane", "C12C3C4C5C1C6C2C3C4C56", 6, 7, 7, {4, 4, 4, 4, 4, 5}},
    {"porphine", "C1=CC2=NC1=CC3=CC=C(N3)C=C4C=CC(=N4)C=C5C=CC(=C2)N5", 5, 5, 5, {5, 5, 5, 5, 16}},
    {"[2.2.2]cryptand", "C1COCCOCCN2CCOCCOCCN1CCOCCOCC2", 2, 3, 3, {18, 18}},
    {"[2.2]paracyclophane", "C1Cc2ccc(cc2)CCc2ccc1cc2", 3, 6, 3, {6, 6, 12}},
    {"rdkit-9064", "c1ccc2c(c1)C3CC3C4CC5CC4CC25", 5, 6, 5, {3, 5, 5, 6, 8}},
    {"K4", "C12C3C1C23", 3, 4, 4, {3, 3, 3}},
    {"spiro[4.5]decane", "C1CCC2(C1)CCCCC2", 2, 2, 2, {5, 6}},
    {"cyclobutane-cyclophane", "C12CC(C2)CC3CC(C3)C1", 3, 6, 3, {4, 4, 8}},
    {"C34 macrocycle", "C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1", 1, 1, 1, {34}},
    {"dodecahedrane", "C12C3C4C5C1C6C7C2C8C3C9C4C1C5C6C2C7C8C9C12", 11, 12, 12,
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5}},
    {"C60", "C12=C3C4=C5C6=C1C7=C8C9=C1C%10=C%11C(=C29)C3=C2C3=C4C4=C5C5=C9C6=C7C6=C7C8=C1C1=C8C%10=C%10C%11=C2C2=C3C3=C4C4=C5C5=C%11C%12=C(C6=C95)C7=C1C1=C%12C5=C%11C4=C3C3=C5C(=C81)C%10=C23",
        31, 32, 32, {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
                     6, 6, 6, 6, 6, 6, 6, 6, 6}},
};
#define RT_TABLE_LEN ((int)(sizeof(RT_TABLE) / sizeof(RT_TABLE[0])))

#endif /* RING_TEST_UTIL_H */
```

`tests/unit/test_rings.c` (primeira versão; cresce nas Tasks 6 e 7):

```c
/* Public ring-perception API: SSSR, Unique Ring Families, smallest rings. */
#include <stdio.h>
#include <math.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static void test_api_null_and_acyclic(void) {
    const int* p = NULL;
    RT_CHECK(smiles_urf_count(NULL) == 0, "urf_count(NULL)");
    RT_CHECK(smiles_urf_size(NULL, 0) == -1, "urf_size(NULL)");
    RT_CHECK(smiles_urf_atoms(NULL, 0, &p) == -1 && p == NULL, "urf_atoms(NULL)");
    RT_CHECK(smiles_atom_smallest_ring(NULL, 0) == -1, "atom_smallest_ring(NULL)");
    RT_CHECK(!smiles_aromaticity_is_approximate(NULL), "approximate(NULL)");
    SmilesGraph* g = smiles_parse_ex("CCO", SMILES_PARSE_DETECT_RINGS);
    RT_CHECK(g && g->ring_info == NULL, "acyclic: ring_info NULL");
    RT_CHECK(smiles_urf_count(g) == 0, "acyclic: 0 URFs");
    RT_CHECK(smiles_atom_smallest_ring(g, 1) == 0, "acyclic: atom not in ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 3) == -1, "acyclic: invalid atom");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 1) == 0, "acyclic: bridge bond");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 2) == -1, "acyclic: not bonded");
    RT_CHECK(smiles_atom_urfs(g, 0, &p) == 0, "acyclic: atom in no URF");
    smiles_graph_free(g);
}

/* Old code leaked ring_pool when no ring was recorded (C34: ring > 32 atoms).
 * Under ASan the leak fails this binary at exit. */
static void test_no_leak_on_large_ring(void) {
    SmilesGraph* g = smiles_parse_ex("C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1", SMILES_PARSE_DETECT_RINGS);
    RT_CHECK(g != NULL, "C34 parses");
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Ring perception: public API ===\n");
    test_api_null_and_acyclic();
    test_no_leak_on_large_ring();
    printf(rt_failures ? "  %d failure(s)\n" : "  all ring API tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
```

`Makefile`: alvo `test-rings` (padrão idêntico ao da Task 1, compilando `test_rings.c`), acrescentado a `test:` e `test_rings` a `MEMCHECK_TESTS`.

- [ ] **Step 2: Ver falhar**

Run: `make test-rings; echo "exit=$?"`
Expected: erro de compilação (`smiles_urf_count` não declarada; `SmilesGraph` sem `ring_info`), `exit=2`.

- [ ] **Step 3: Implementar a struct, o campo e as declarações**

Imediatamente antes de `typedef struct SmilesGraph {`:

```c
/**
 * Ring perception results beyond the SSSR, filled by smiles_detect_rings().
 * Read it through the smiles_urf_* and smiles_*_smallest_ring accessors; the
 * layout is internal and may change between versions.
 * Unique Ring Families: Kolodzik, Urbaczek & Rarey (2012), doi:10.1021/ci200629w.
 */
typedef struct SmilesRingInfo {
    int num_urfs;
    int* urf_size;          /* [num_urfs] ring size of every cycle in the URF */
    int* urf_atom_ptr;      /* [num_urfs + 1] offsets into urf_atoms */
    int* urf_atoms;         /* atoms of each URF, ascending */
    int* urf_bond_ptr;      /* [num_urfs + 1] offsets into urf_bonds */
    int* urf_bonds;         /* CSR slot (direction u < v) of each bond, ascending */
    double* urf_rc_count;   /* [num_urfs] relevant cycles; INFINITY if not representable */
    int* atom_urf_ptr;      /* [num_atoms + 1] offsets into atom_urfs */
    int* atom_urfs;         /* URF ids containing each atom, ascending */
    int* atom_min_ring;     /* [num_atoms] smallest relevant cycle through the atom, 0 = acyclic */
    int* edge_min_ring;     /* [num_edges] same per CSR slot (both directions), 0 = bridge */
    int num_rcfs;           /* relevant cycle families (for enumeration) */
    int* rcf_urf;           /* [num_rcfs] owning URF */
    int* rcf_desc;          /* [num_rcfs * 6] system, r, p, q, x, length (global atoms;
                               x = -1 odd family, -2 single-cycle system) */
    int num_systems;        /* biconnected ring systems */
    int* sys_edge_ptr;      /* [num_systems + 1] offsets into sys_edges */
    int* sys_edges;         /* CSR slots (u < v) of each system */
    int* atom_rank;         /* [num_atoms] canonical WL ranks, or NULL if never needed */
    bool aromaticity_approximate; /* set when a URF exceeded the aromaticity cycle cap */
} SmilesRingInfo;
```

No fim de `SmilesGraph`, após `bool is_arena_alloc;`:

```c

    // Ring families and ring membership (NULL = no rings or not computed)
    SmilesRingInfo* ring_info;
```

Após a declaração de `smiles_detect_aromaticity`:

```c
/* ===== Unique Ring Families and ring membership ===== */

/**
 * @brief Number of Unique Ring Families found by smiles_detect_rings()
 * @param graph Molecular graph (may be NULL)
 * @return URF count; 0 for NULL, acyclic, or rings not detected
 * @complexity O(1)
 */
int smiles_urf_count(const SmilesGraph* graph);

/**
 * @brief Ring size shared by every relevant cycle of a URF
 * @param graph Molecular graph
 * @param urf URF index in [0, smiles_urf_count(graph))
 * @return Ring size, or -1 for invalid input
 * @complexity O(1)
 */
int smiles_urf_size(const SmilesGraph* graph, int urf);

/**
 * @brief Atoms covered by a URF (union of its relevant cycles)
 * @param graph Molecular graph
 * @param urf URF index
 * @param atoms Receives a pointer to the ascending atom list (owned by the graph); may be NULL
 * @return Number of atoms, or -1 for invalid input (then *atoms = NULL)
 * @complexity O(1)
 */
int smiles_urf_atoms(const SmilesGraph* graph, int urf, const int** atoms);

/**
 * @brief Bonds covered by a URF, as CSR slots of the direction u < v
 * @param graph Molecular graph
 * @param urf URF index
 * @param edges Receives a pointer to the ascending slot list (owned by the graph); may be NULL
 * @return Number of bonds, or -1 for invalid input (then *edges = NULL)
 * @complexity O(1)
 */
int smiles_urf_bonds(const SmilesGraph* graph, int urf, const int** edges);

/**
 * @brief Number of relevant cycles in a URF
 * @param graph Molecular graph
 * @param urf URF index
 * @return Cycle count (INFINITY if not representable), or -1.0 for invalid input
 * @complexity O(1)
 */
double smiles_urf_cycle_count(const SmilesGraph* graph, int urf);

/**
 * @brief URFs that contain an atom
 * @param graph Molecular graph
 * @param atom Atom index
 * @param urfs Receives a pointer to the ascending URF id list (owned by the graph); may be NULL
 * @return Number of URFs (0 if acyclic), or -1 for invalid input
 * @complexity O(1)
 */
int smiles_atom_urfs(const SmilesGraph* graph, int atom, const int** urfs);

/**
 * @brief Size of the smallest ring through an atom (exact, atom-order invariant)
 * @param graph Molecular graph
 * @param atom Atom index
 * @return Ring size, 0 if the atom is in no ring, -1 for invalid input
 * @complexity O(1)
 */
int smiles_atom_smallest_ring(const SmilesGraph* graph, int atom);

/**
 * @brief Size of the smallest ring through a bond (exact, atom-order invariant)
 * @param graph Molecular graph
 * @param u First atom
 * @param v Second atom
 * @return Ring size, 0 for a non-ring bond, -1 if u and v are not bonded or invalid
 * @complexity O(deg(u))
 */
int smiles_bond_smallest_ring(const SmilesGraph* graph, int u, int v);

/**
 * @brief Whether aromaticity used a truncated set of candidate rings
 * @param graph Molecular graph
 * @return true if some URF had more relevant cycles than SMILES_AROMATIC_CYCLE_CAP
 * @complexity O(1)
 */
bool smiles_aromaticity_is_approximate(const SmilesGraph* graph);

/** Callback for smiles_urf_enumerate_cycles: ordered ring atoms; return false to stop. */
typedef bool (*SmilesCycleCallback)(const int* atoms, int size, void* ctx);

/**
 * @brief Enumerate the relevant cycles of a URF as ordered atom lists
 * @param graph Molecular graph (rings detected)
 * @param urf URF index
 * @param max_cycles Maximum number of cycles to deliver (>= 0)
 * @param callback Called once per cycle with consecutive bonded atoms
 * @param ctx User pointer passed to callback
 * @return Cycles delivered; -1 if max_cycles was reached before the URF was
 *         exhausted (or the callback stopped early); -2 on invalid input or
 *         allocation failure
 * @complexity O(cycles * ring size + V_s + E_s) per family, V_s/E_s = ring system size
 */
int smiles_urf_enumerate_cycles(const SmilesGraph* graph, int urf, int max_cycles,
                                SmilesCycleCallback callback, void* ctx);
```

- [ ] **Step 4: Macros de alocação, inicialização, liberação e acessores**

Logo após `#include <ctype.h>` da seção de implementação:

```c
/* Allocator hooks for ring perception (stb-style). Define all four before
 * including the implementation to override (tests inject failures this way). */
#ifndef SMILES_MALLOC
#define SMILES_MALLOC(sz)      malloc(sz)
#define SMILES_CALLOC(n, sz)   calloc((n), (sz))
#define SMILES_REALLOC(p, sz)  realloc((p), (sz))
#define SMILES_FREE(p)         free(p)
#endif
```

Em `smiles_graph_alloc_arena`, após `graph->ring_pool = NULL;`:

```c
    graph->ring_info = NULL;
```

Substituir `smiles_graph_free` inteira por:

```c
/* Release every ring-perception allocation and reset the ring fields. */
static void smiles__ring_clear(SmilesGraph* graph) {
    SMILES_FREE(graph->ring_sizes);
    SMILES_FREE(graph->ring_atoms);
    SMILES_FREE(graph->ring_pool);
    SMILES_FREE(graph->ring_info);
    graph->ring_sizes = NULL;
    graph->ring_atoms = NULL;
    graph->ring_pool = NULL;
    graph->ring_info = NULL;
    graph->ring_count = 0;
}

void smiles_graph_free(SmilesGraph* graph) {
    if (!graph) return;

    /* Ring data is always heap-allocated, even for arena graphs. */
    smiles__ring_clear(graph);

    /* Arena allocation: everything in one block, single free */
    if (!graph->is_arena_alloc) {
        free(graph);
    }
}
```

No código antigo de `smiles_detect_rings`, trocar o bloco inicial de liberação (de `/* Free existing ring data if present (idempotent operation) */` até `graph->ring_count = 0;`) por `smiles__ring_clear(graph);`.

Logo após `smiles_bond_count` (implementação), os acessores:

```c
static const SmilesRingInfo* smiles__ring_info_for_urf(const SmilesGraph* g, int urf) {
    if (!g || !g->ring_info || urf < 0 || urf >= g->ring_info->num_urfs) return NULL;
    return g->ring_info;
}

int smiles_urf_count(const SmilesGraph* graph) {
    return (graph && graph->ring_info) ? graph->ring_info->num_urfs : 0;
}

int smiles_urf_size(const SmilesGraph* graph, int urf) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    return ri ? ri->urf_size[urf] : -1;
}

int smiles_urf_atoms(const SmilesGraph* graph, int urf, const int** atoms) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri) {
        if (atoms) *atoms = NULL;
        return -1;
    }
    if (atoms) *atoms = ri->urf_atoms + ri->urf_atom_ptr[urf];
    return ri->urf_atom_ptr[urf + 1] - ri->urf_atom_ptr[urf];
}

int smiles_urf_bonds(const SmilesGraph* graph, int urf, const int** edges) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri) {
        if (edges) *edges = NULL;
        return -1;
    }
    if (edges) *edges = ri->urf_bonds + ri->urf_bond_ptr[urf];
    return ri->urf_bond_ptr[urf + 1] - ri->urf_bond_ptr[urf];
}

double smiles_urf_cycle_count(const SmilesGraph* graph, int urf) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    return ri ? ri->urf_rc_count[urf] : -1.0;
}

int smiles_atom_urfs(const SmilesGraph* graph, int atom, const int** urfs) {
    if (urfs) *urfs = NULL;
    if (!graph || atom < 0 || atom >= graph->num_atoms) return -1;
    const SmilesRingInfo* ri = graph->ring_info;
    if (!ri) return 0;
    if (urfs) *urfs = ri->atom_urfs + ri->atom_urf_ptr[atom];
    return ri->atom_urf_ptr[atom + 1] - ri->atom_urf_ptr[atom];
}

int smiles_atom_smallest_ring(const SmilesGraph* graph, int atom) {
    if (!graph || atom < 0 || atom >= graph->num_atoms) return -1;
    return graph->ring_info ? graph->ring_info->atom_min_ring[atom] : 0;
}

int smiles_bond_smallest_ring(const SmilesGraph* graph, int u, int v) {
    if (!graph || u < 0 || u >= graph->num_atoms || v < 0 || v >= graph->num_atoms) return -1;
    for (int e = graph->row_ptr[u]; e < graph->row_ptr[u + 1]; e++) {
        if (graph->col_indices[e] == v) {
            return graph->ring_info ? graph->ring_info->edge_min_ring[e] : 0;
        }
    }
    return -1;
}

bool smiles_aromaticity_is_approximate(const SmilesGraph* graph) {
    return graph && graph->ring_info && graph->ring_info->aromaticity_approximate;
}
```

`bindings/python/sml.py`, após `("is_arena_alloc", ctypes.c_bool),`:

```python
        ("ring_info", ctypes.c_void_p),
```

- [ ] **Step 5: Ver passar**

Run: `make test-rings; echo "exit=$?"`
Expected: `all ring API tests passed`, sem relatório do LeakSanitizer, `exit=0`. (A Task 7 implementa `smiles_urf_enumerate_cycles`; até lá ela só está declarada, o que compila.)

- [ ] **Step 6: Suíte completa e commit**

Run: `make test > /tmp/t2.out 2>&1; echo "exit=$?"; make memcheck > /tmp/m2.out 2>&1; echo "memcheck=$?"`
Expected: `exit=0`, `memcheck=0`.

```bash
git add include/smiles.h bindings/python/sml.py tests/unit/ring_test_util.h tests/unit/test_rings.c Makefile
git commit -m "feat(rings): add SmilesRingInfo, URF accessors and allocator hooks; fix ring pool leak"
```

---

### Task 3: Ordenação estável com contexto e ranks Weisfeiler–Lehman inteiros

**Files:**
- Modify: `include/smiles.h` — inserir o bloco abaixo imediatamente antes da linha `/* ===== SSSR (Ring Perception) - DFS Helper ===== */`
- Create: `tests/unit/test_ring_internal.c`
- Modify: `Makefile` (`test-ring-internal`)

**Interfaces:**
- Produces:
  - `typedef int (*SmilesRingCmp)(int a, int b, const void* ctx);`
  - `void smiles__ring_sort(int* idx, int* tmp, int n, SmilesRingCmp cmp, const void* ctx);` — estável, O(n log n).
  - `int smiles__ring_cmp_int(int a, int b, const void* ctx);` — compara os próprios valores.
  - `bool smiles__ring_wl_ranks(const SmilesGraph* g, int* rank);` — ranks densos 0..k−1; `false` em falha de alocação.

- [ ] **Step 1: Teste que falha**

`tests/unit/test_ring_internal.c`:

```c
/* Internal building blocks of ring perception (smiles__ring_*). */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static int cmp_key(int a, int b, const void* ctx) {
    const int* key = (const int*)ctx;
    return (key[a] > key[b]) - (key[a] < key[b]);
}

static void test_sort_stable(void) {
    int key[8] = {3, 1, 2, 1, 3, 0, 2, 1};
    int idx[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    int tmp[8];
    int expect[8] = {5, 1, 3, 7, 2, 6, 0, 4};
    smiles__ring_sort(idx, tmp, 8, cmp_key, key);
    RT_CHECK(memcmp(idx, expect, sizeof expect) == 0, "stable index sort");
}

static SmilesGraph* parse0(const char* smi) {
    return smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
}

static void test_wl_benzene_single_class(void) {
    SmilesGraph* g = parse0("c1ccccc1");
    int rank[6];
    RT_CHECK(smiles__ring_wl_ranks(g, rank), "wl ok");
    for (int i = 0; i < 6; i++) RT_CHECK(rank[i] == 0, "benzene atom %d rank %d", i, rank[i]);
    smiles_graph_free(g);
}

static void test_wl_toluene_classes(void) {
    SmilesGraph* g = parse0("Cc1ccccc1");   /* 0 methyl, 1 ipso, 2/6 ortho, 3/5 meta, 4 para */
    int r[7];
    RT_CHECK(smiles__ring_wl_ranks(g, r), "wl ok");
    RT_CHECK(r[2] == r[6] && r[3] == r[5], "symmetric pairs share ranks");
    RT_CHECK(r[0] != r[1] && r[1] != r[2] && r[2] != r[3] && r[3] != r[4] && r[0] != r[4],
             "five distinct classes");
    smiles_graph_free(g);
}

static void test_wl_permutation_invariant(void) {
    SmilesGraph* g = parse0("CC(=O)Nc1ccc(O)cc1");
    int n = g->num_atoms, perm[16], r1[16], r2[16];
    unsigned seed = 7;
    for (int i = 0; i < n; i++) perm[i] = i;
    rt_shuffle(perm, n, &seed);
    SmilesGraph* h = rt_permute(g, perm);
    RT_CHECK(smiles__ring_wl_ranks(g, r1) && smiles__ring_wl_ranks(h, r2), "wl ok");
    for (int i = 0; i < n; i++) RT_CHECK(r1[i] == r2[perm[i]], "rank of atom %d invariant", i);
    smiles_graph_free(g);
    smiles_graph_free(h);
}

int main(void) {
    printf("=== Ring perception: internals ===\n");
    test_sort_stable();
    test_wl_benzene_single_class();
    test_wl_toluene_classes();
    test_wl_permutation_invariant();
    printf(rt_failures ? "  %d failure(s)\n" : "  all internal ring tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
```

`Makefile`: alvo `test-ring-internal` (compila `test_ring_internal.c`), em `test:` e `test_ring_internal` em `MEMCHECK_TESTS`.

- [ ] **Step 2: Ver falhar**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: erro de compilação (`smiles__ring_sort` não declarada), `exit=2`.

- [ ] **Step 3: Implementar**

```c
/* ===== RING PERCEPTION: SSSR, Relevant Cycles, Unique Ring Families =====
 *
 * design/specs/2026-10-11-ring-perception-urf-design.md
 *   1. simple-graph check, acyclic fast path;
 *   2. ring systems = biconnected components with a cycle (iterative
 *      Hopcroft-Tarjan, no recursion);
 *   3. per system: single cycle (nu = 1), or Vismara cycle families with a
 *      two-pass BFS, GF(2) relevance with B< / B=, and the URF relation of
 *      Kolodzik et al. (2012), mirroring RingDecomposerLib (Flachsenberg,
 *      Andresen & Rarey 2017);
 *   4. SSSR = greedy minimum basis over relevant prototypes in canonical order
 *      (integer Weisfeiler-Lehman ranks, atom index as last tie-break).
 * Internal helpers use the smiles__ring_ prefix and external linkage so the
 * test suites can call them; they are not part of the public API.
 */

typedef int (*SmilesRingCmp)(int a, int b, const void* ctx);

/* Grow a typed dynamic array to hold `need` elements; ok becomes false on OOM. */
#define SMILES_RING_RESERVE(ptr, cap, need, ok)                              \
    do {                                                                     \
        if ((need) > (cap)) {                                                \
            int nc_ = (cap) > 0 ? (cap) : 16;                                \
            while (nc_ < (need)) nc_ *= 2;                                   \
            void* q_ = SMILES_REALLOC((ptr), (size_t)nc_ * sizeof(*(ptr)));  \
            if (q_) { (ptr) = q_; (cap) = nc_; } else { (ok) = false; }      \
        }                                                                    \
    } while (0)

/**
 * Stable merge sort of an index array with a context comparator (qsort has no
 * context and a global would not be thread-safe). tmp must hold n ints.
 * @complexity O(n log n)
 */
void smiles__ring_sort(int* idx, int* tmp, int n, SmilesRingCmp cmp, const void* ctx) {
    if (n < 2) return;
    int h = n / 2;
    smiles__ring_sort(idx, tmp, h, cmp, ctx);
    smiles__ring_sort(idx + h, tmp, n - h, cmp, ctx);
    int i = 0, j = h, k = 0;
    while (i < h && j < n) tmp[k++] = (cmp(idx[j], idx[i], ctx) < 0) ? idx[j++] : idx[i++];
    while (i < h) tmp[k++] = idx[i++];
    while (j < n) tmp[k++] = idx[j++];
    memcpy(idx, tmp, (size_t)n * sizeof(int));
}

/* Comparator on the values themselves (sorting plain int arrays). */
int smiles__ring_cmp_int(int a, int b, const void* ctx) {
    (void)ctx;
    return (a > b) - (a < b);
}

typedef struct {
    const int* rows;
    int width;
} SmilesRingRowCtx;

static int smiles__ring_cmp_rows(int a, int b, const void* ctx) {
    const SmilesRingRowCtx* c = (const SmilesRingRowCtx*)ctx;
    const int* ra = c->rows + (size_t)a * (size_t)c->width;
    const int* rb = c->rows + (size_t)b * (size_t)c->width;
    for (int k = 0; k < c->width; k++) {
        if (ra[k] != rb[k]) return ra[k] < rb[k] ? -1 : 1;
    }
    return 0;
}

/* Dense ranks from a sorted index order; returns the number of classes. */
static int smiles__ring_dense_ranks(const int* idx, int n, int* rank,
                                    SmilesRingCmp cmp, const void* ctx) {
    int cls = 0;
    for (int i = 0; i < n; i++) {
        if (i > 0 && cmp(idx[i - 1], idx[i], ctx) != 0) cls++;
        rank[idx[i]] = cls;
    }
    return n > 0 ? cls + 1 : 0;
}

/**
 * Integer Weisfeiler-Lehman colour refinement. rank[v] depends only on the
 * labelled graph (element, charge, isotope, input aromaticity, degree, explicit
 * H, bond orders), never on atom order, except among atoms the refinement
 * cannot separate. Integer-only: identical on every platform.
 * @return false on allocation failure
 * @complexity O(k (V + E) log V), k = rounds until the partition is stable (k <= V)
 */
bool smiles__ring_wl_ranks(const SmilesGraph* g, int* rank) {
    int n = g->num_atoms;
    if (n <= 0) return true;
    int maxdeg = 0;
    for (int v = 0; v < n; v++) {
        int d = g->row_ptr[v + 1] - g->row_ptr[v];
        if (d > maxdeg) maxdeg = d;
    }
    int width = 1 + 2 * maxdeg;
    if (width < 6) width = 6;
    int* rows = (int*)SMILES_MALLOC((size_t)n * (size_t)width * sizeof(int));
    int* idx = (int*)SMILES_MALLOC((size_t)n * sizeof(int));
    int* tmp = (int*)SMILES_MALLOC((size_t)n * sizeof(int));
    int* pairs = (int*)SMILES_MALLOC((size_t)(2 * maxdeg + 2) * sizeof(int));
    if (!rows || !idx || !tmp || !pairs) {
        SMILES_FREE(rows); SMILES_FREE(idx); SMILES_FREE(tmp); SMILES_FREE(pairs);
        return false;
    }
    SmilesRingRowCtx ctx = { rows, width };
    for (int v = 0; v < n; v++) {
        int* r = rows + (size_t)v * (size_t)width;
        const SmilesAtom* a = &g->atoms[v];
        for (int k = 0; k < width; k++) r[k] = INT_MIN;
        r[0] = (int)a->type;
        r[1] = a->charge;
        r[2] = (int)a->isotope;
        r[3] = (int)a->is_aromatic;
        r[4] = g->row_ptr[v + 1] - g->row_ptr[v];
        r[5] = a->hydrogen_count;
        idx[v] = v;
    }
    smiles__ring_sort(idx, tmp, n, smiles__ring_cmp_rows, &ctx);
    int classes = smiles__ring_dense_ranks(idx, n, rank, smiles__ring_cmp_rows, &ctx);
    for (;;) {
        for (int v = 0; v < n; v++) {
            int* r = rows + (size_t)v * (size_t)width;
            int d = 0;
            for (int e = g->row_ptr[v]; e < g->row_ptr[v + 1]; e++) {
                int b = (int)g->bond_types[e], c = rank[g->col_indices[e]];
                int p = d;
                while (p > 0 && (pairs[2 * (p - 1)] > b ||
                                 (pairs[2 * (p - 1)] == b && pairs[2 * (p - 1) + 1] > c))) {
                    pairs[2 * p] = pairs[2 * (p - 1)];
                    pairs[2 * p + 1] = pairs[2 * (p - 1) + 1];
                    p--;
                }
                pairs[2 * p] = b;
                pairs[2 * p + 1] = c;
                d++;
            }
            r[0] = rank[v];
            for (int k = 0; k < 2 * d; k++) r[1 + k] = pairs[k];
            for (int k = 1 + 2 * d; k < width; k++) r[k] = INT_MIN;
            idx[v] = v;
        }
        smiles__ring_sort(idx, tmp, n, smiles__ring_cmp_rows, &ctx);
        int next = smiles__ring_dense_ranks(idx, n, rank, smiles__ring_cmp_rows, &ctx);
        if (next == classes) break;
        classes = next;
    }
    SMILES_FREE(rows); SMILES_FREE(idx); SMILES_FREE(tmp); SMILES_FREE(pairs);
    return true;
}
```

- [ ] **Step 4: Ver passar**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: `all internal ring tests passed`, `exit=0`.

- [ ] **Step 5: Commit**

```bash
git add include/smiles.h tests/unit/test_ring_internal.c Makefile
git commit -m "feat(rings): add context-aware stable sort and integer Weisfeiler-Lehman ranks"
```

---

### Task 4: Grafo simples, gêmeos de CSR e decomposição em sistemas de anéis (iterativa)

**Files:**
- Modify: `include/smiles.h` (acrescentar ao bloco da Task 3)
- Modify: `tests/unit/test_ring_internal.c`

**Interfaces:**
- Consumes: `SMILES_RING_RESERVE`, alocadores (Task 2/3).
- Produces:
  - `bool smiles__ring_is_simple(const SmilesGraph* g);` — sem laço nem aresta repetida; não aloca.
  - `void smiles__ring_twins(const SmilesGraph* g, int* twin);` — `twin[e]` = slot da direção oposta; `twin` com `num_edges` posições.
  - `int smiles__ring_slot_src(const SmilesGraph* g, int e);` — átomo de origem do slot `e` (busca binária).
  - `int smiles__ring_components(const SmilesGraph* g);` — número de componentes conexos, −1 em OOM.
  - `typedef struct { int num_systems; int* edge_ptr; int* edges; } SmilesRingSystems;`
  - `bool smiles__ring_decompose(const SmilesGraph* g, const int* twin, SmilesRingSystems* out);` e `void smiles__ring_systems_free(SmilesRingSystems* s);`
  - Slot canônico de uma ligação = slot da direção `u < v`.

- [ ] **Step 1: Testes que falham** (acrescentar a `test_ring_internal.c` e chamar na `main`)

```c
static SmilesRingSystems systems_of(const SmilesGraph* g) {
    SmilesRingSystems s;
    int* twin = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    smiles__ring_twins(g, twin);
    if (!smiles__ring_decompose(g, twin, &s)) s.num_systems = -1;
    free(twin);
    return s;
}

static int system_size(const SmilesRingSystems* s, int i) {
    return s->edge_ptr[i + 1] - s->edge_ptr[i];
}

static void test_decompose_cases(void) {
    struct { const char* smi; int nsys; int sizes[4]; } cases[] = {
        {"CCO", 0, {0}},
        {"c1ccc2ccccc2c1", 1, {11}},
        {"c1ccccc1-c1ccccc1", 2, {6, 6}},
        {"C1CCC2(C1)CCCCC2", 2, {5, 6}},
        {"CC1CC1", 1, {3}},
    };
    for (int c = 0; c < 5; c++) {
        SmilesGraph* g = smiles_parse_ex(cases[c].smi, SMILES_PARSE_SYNTAX_ONLY);
        SmilesRingSystems s = systems_of(g);
        RT_CHECK(s.num_systems == cases[c].nsys, "%s: %d systems (expected %d)",
                 cases[c].smi, s.num_systems, cases[c].nsys);
        if (s.num_systems == cases[c].nsys) {
            int got[4];
            for (int i = 0; i < s.num_systems; i++) got[i] = system_size(&s, i);
            qsort(got, (size_t)s.num_systems, sizeof(int), rt_cmp_int);
            for (int i = 0; i < s.num_systems; i++)
                RT_CHECK(got[i] == cases[c].sizes[i], "%s: system %d has %d edges", cases[c].smi, i, got[i]);
        }
        smiles__ring_systems_free(&s);
        smiles_graph_free(g);
    }
}

/* 100000-atom ring and chain: recursion depth would overflow the stack. */
static void test_decompose_no_recursion(void) {
    int n = 100000;
    char* smi = (char*)malloc((size_t)n + 8);
    smi[0] = 'C'; smi[1] = '1';
    memset(smi + 2, 'C', (size_t)(n - 2));
    smi[n] = 'C'; smi[n + 1] = '1'; smi[n + 2] = '\0';
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    RT_CHECK(g && g->num_atoms == n, "giant ring parses");
    SmilesRingSystems s = systems_of(g);
    RT_CHECK(s.num_systems == 1 && system_size(&s, 0) == n, "giant ring is one system of %d edges", n);
    smiles__ring_systems_free(&s);
    smiles_graph_free(g);

    memset(smi, 'C', (size_t)n);
    smi[n] = '\0';
    g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    s = systems_of(g);
    RT_CHECK(s.num_systems == 0, "giant chain has no ring system");
    smiles__ring_systems_free(&s);
    smiles_graph_free(g);
    free(smi);
}

static void test_is_simple(void) {
    int tu[3] = {0, 1, 2}, tv[3] = {1, 2, 0};
    SmilesGraph* tri = rt_graph_from_edges(3, 3, tu, tv);
    RT_CHECK(smiles__ring_is_simple(tri), "triangle is simple");
    int du[2] = {0, 0}, dv[2] = {1, 1};
    SmilesGraph* dup = rt_graph_from_edges(2, 2, du, dv);
    RT_CHECK(!smiles__ring_is_simple(dup), "duplicate edge detected");
    int lu[1] = {0}, lv[1] = {0};
    SmilesGraph* loop = rt_graph_from_edges(1, 1, lu, lv);
    RT_CHECK(!smiles__ring_is_simple(loop), "self-loop detected");
    smiles_graph_free(tri); smiles_graph_free(dup); smiles_graph_free(loop);
}

static void test_slot_src_and_components(void) {
    SmilesGraph* g = smiles_parse_ex("CC.C1CC1.O", SMILES_PARSE_SYNTAX_ONLY);
    for (int u = 0; u < g->num_atoms; u++)
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++)
            RT_CHECK(smiles__ring_slot_src(g, e) == u, "slot %d belongs to atom %d", e, u);
    RT_CHECK(smiles__ring_components(g) == 3, "three components");
    smiles_graph_free(g);
}
```

- [ ] **Step 2: Ver falhar**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: erro de compilação (`SmilesRingSystems` desconhecido), `exit=2`.

- [ ] **Step 3: Implementar**

```c
/* True if the graph has no self-loop and no repeated neighbour (simple graph).
 * Cycle bases, Vismara families and URFs are defined for simple graphs only.
 * @complexity O(sum of deg^2) without allocation */
bool smiles__ring_is_simple(const SmilesGraph* g) {
    for (int u = 0; u < g->num_atoms; u++) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_indices[e];
            if (v == u) return false;
            for (int f = e + 1; f < g->row_ptr[u + 1]; f++) {
                if (g->col_indices[f] == v) return false;
            }
        }
    }
    return true;
}

/* twin[e] = CSR slot of the opposite direction of slot e (simple graph). */
void smiles__ring_twins(const SmilesGraph* g, int* twin) {
    for (int u = 0; u < g->num_atoms; u++) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            int v = g->col_indices[e];
            if (u >= v) continue;
            for (int f = g->row_ptr[v]; f < g->row_ptr[v + 1]; f++) {
                if (g->col_indices[f] == u) {
                    twin[e] = f;
                    twin[f] = e;
                    break;
                }
            }
        }
    }
}

/* Source atom of CSR slot e: the last u with row_ptr[u] <= e. O(log V). */
int smiles__ring_slot_src(const SmilesGraph* g, int e) {
    int lo = 0, hi = g->num_atoms - 1;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if (g->row_ptr[mid] <= e) lo = mid; else hi = mid - 1;
    }
    return lo;
}

/* Number of connected components (iterative), or -1 on allocation failure. */
int smiles__ring_components(const SmilesGraph* g) {
    int n = g->num_atoms, comps = 0;
    char* seen = (char*)SMILES_CALLOC((size_t)n + 1, 1);
    int* stack = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!seen || !stack) {
        SMILES_FREE(seen); SMILES_FREE(stack);
        return -1;
    }
    for (int s = 0; s < n; s++) {
        if (seen[s]) continue;
        comps++;
        int sp = 0;
        stack[sp++] = s;
        seen[s] = 1;
        while (sp > 0) {
            int u = stack[--sp];
            for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
                int v = g->col_indices[e];
                if (!seen[v]) { seen[v] = 1; stack[sp++] = v; }
            }
        }
    }
    SMILES_FREE(seen); SMILES_FREE(stack);
    return comps;
}

/* Biconnected components that contain a cycle ("ring systems"). */
typedef struct {
    int num_systems;
    int* edge_ptr;   /* [num_systems + 1] offsets into edges */
    int* edges;      /* canonical CSR slots (direction u < v) */
} SmilesRingSystems;

void smiles__ring_systems_free(SmilesRingSystems* s) {
    SMILES_FREE(s->edge_ptr);
    SMILES_FREE(s->edges);
    s->edge_ptr = NULL;
    s->edges = NULL;
    s->num_systems = 0;
}

static int smiles__ring_canon(const SmilesGraph* g, const int* twin, int u, int e) {
    return (u < g->col_indices[e]) ? e : twin[e];
}

/**
 * Ring systems via an iterative Hopcroft-Tarjan DFS with an explicit vertex
 * stack and edge stack (no recursion, safe for 10^5+ atom chains and rings).
 * Components with a single edge (bridges) are discarded.
 * @return false on allocation failure (out is left empty)
 * @complexity O(V + E)
 */
bool smiles__ring_decompose(const SmilesGraph* g, const int* twin, SmilesRingSystems* out) {
    int n = g->num_atoms, m = g->num_edges / 2;
    out->num_systems = 0;
    out->edge_ptr = NULL;
    out->edges = NULL;
    int* disc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* low = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* it = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* pedge = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* vstack = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* estack = (int*)SMILES_MALLOC(((size_t)m + 1) * sizeof(int));
    int* ptr = (int*)SMILES_MALLOC(((size_t)m + 2) * sizeof(int));
    int* edges = (int*)SMILES_MALLOC(((size_t)m + 1) * sizeof(int));
    bool ok = disc && low && it && pedge && vstack && estack && ptr && edges;
    if (ok) {
        int time = 0, nsys = 0, nedges = 0;
        ptr[0] = 0;
        for (int v = 0; v < n; v++) disc[v] = -1;
        for (int s = 0; s < n; s++) {
            if (disc[s] != -1) continue;
            int sp = 0, ep = 0;
            vstack[sp++] = s;
            disc[s] = low[s] = time++;
            it[s] = g->row_ptr[s];
            pedge[s] = -1;
            while (sp > 0) {
                int u = vstack[sp - 1];
                if (it[u] < g->row_ptr[u + 1]) {
                    int e = it[u]++;
                    int v = g->col_indices[e];
                    int ce = smiles__ring_canon(g, twin, u, e);
                    if (ce == pedge[u]) continue;
                    if (disc[v] == -1) {
                        estack[ep++] = ce;
                        pedge[v] = ce;
                        disc[v] = low[v] = time++;
                        it[v] = g->row_ptr[v];
                        vstack[sp++] = v;
                    } else if (disc[v] < disc[u]) {
                        estack[ep++] = ce;
                        if (disc[v] < low[u]) low[u] = disc[v];
                    }
                } else {
                    sp--;
                    if (sp > 0) {
                        int p = vstack[sp - 1];
                        if (low[u] < low[p]) low[p] = low[u];
                        if (low[u] >= disc[p]) {
                            int start = nedges, ce;
                            do {
                                ce = estack[--ep];
                                edges[nedges++] = ce;
                            } while (ce != pedge[u]);
                            if (nedges - start >= 2) ptr[++nsys] = nedges;
                            else nedges = start;   /* a bridge, not a ring system */
                        }
                    }
                }
            }
        }
        out->num_systems = nsys;
        out->edge_ptr = ptr;
        out->edges = edges;
        ptr = NULL;
        edges = NULL;
    }
    SMILES_FREE(disc); SMILES_FREE(low); SMILES_FREE(it); SMILES_FREE(pedge);
    SMILES_FREE(vstack); SMILES_FREE(estack); SMILES_FREE(ptr); SMILES_FREE(edges);
    return ok;
}
```

- [ ] **Step 4: Ver passar e commit**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: `all internal ring tests passed`, `exit=0`.

```bash
git add include/smiles.h tests/unit/test_ring_internal.c
git commit -m "feat(rings): iterative biconnected decomposition into ring systems"
```

---

### Task 5: Solver por sistema — BFS em duas passagens, famílias de Vismara, relevância, URFs, SSSR

**Files:**
- Modify: `include/smiles.h` (acrescentar ao bloco)
- Modify: `tests/unit/test_ring_internal.c`

**Interfaces:**
- Consumes: Task 3 (`smiles__ring_sort`, `smiles__ring_cmp_int`, `SMILES_RING_RESERVE`), Task 4 (`smiles__ring_slot_src`, `SmilesRingSystems`).
- Produces:
  - `SmilesRingLocal` (visão local de um sistema; ids locais em ordem canônica (rank, índice global)) com `n, m, words, gv, ge, eu, ev, row, col, eid, pos` e as matrizes `dist, pred, reach, npath` (alocadas por `smiles__ring_local_apsp`).
  - `bool smiles__ring_local_build(const SmilesGraph* g, const int* sys_edges, int m, const int* rank, int* loc, SmilesRingLocal* L);` (`loc`: rascunho global com `num_atoms` posições, todo −1 na entrada e na saída; `rank` pode ser `NULL` ⇒ ordem pelo índice).
  - `void smiles__ring_local_free(SmilesRingLocal* L);`
  - `void smiles__ring_bfs_root(const SmilesRingLocal* L, int r, int* dist, int* pred, unsigned char* reach, double* npath, int* queue, unsigned char* color);` (uma raiz; linhas de tamanho `n`).
  - `SmilesRingFamily { int r, p, q, x, weight, urf; double rc; }` (ids locais; `x = -1` ímpar; `urf = -1` não relevante).
  - `SmilesRingSolution { SmilesRingFamily* fam; int nfam, capfam; uint64_t* proto; int capproto; uint64_t* uni; int num_urfs; int* sssr; int nsssr; }`
  - `bool smiles__ring_solve(SmilesRingLocal* L, int nu, const int* rank, SmilesRingSolution* S);` e `void smiles__ring_solution_free(SmilesRingSolution* S);`
  - `void smiles__ring_cycle_order(const SmilesRingLocal* L, const uint64_t* bits, int* out_local, int* nb1, int* nb2);` — ciclo ordenado começando no menor id local, seguindo para o vizinho de menor id.

- [ ] **Step 1: Testes que falham**

```c
/* Sum over all systems of a molecule using the internal solver (nu = 1
 * systems counted directly), so totals match the public-API table. */
static bool solve_totals(const char* smi, int* nu_out, int* rc_out, int* urf_out, int* sssr, int* nsssr) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    if (!g) return false;
    int n = g->num_atoms;
    int* twin = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* rank = (int*)malloc((size_t)n * sizeof(int));
    int* loc = (int*)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) loc[i] = -1;
    smiles__ring_twins(g, twin);
    SmilesRingSystems s;
    bool ok = smiles__ring_decompose(g, twin, &s) && smiles__ring_wl_ranks(g, rank);
    int nu_t = 0, urf_t = 0, k = 0;
    double rc_t = 0;
    for (int i = 0; ok && i < s.num_systems; i++) {
        SmilesRingLocal L;
        int m = s.edge_ptr[i + 1] - s.edge_ptr[i];
        ok = smiles__ring_local_build(g, s.edges + s.edge_ptr[i], m, rank, loc, &L);
        if (!ok) break;
        int nu = m - L.n + 1;
        nu_t += nu;
        if (nu == 1) {
            rc_t += 1; urf_t += 1; sssr[k++] = m;
        } else {
            SmilesRingSolution S;
            ok = smiles__ring_solve(&L, nu, rank, &S);
            if (ok) {
                urf_t += S.num_urfs;
                for (int f = 0; f < S.nfam; f++) if (S.fam[f].urf >= 0) rc_t += S.fam[f].rc;
                for (int j = 0; j < S.nsssr; j++) sssr[k++] = S.fam[S.sssr[j]].weight;
                ok = (S.nsssr == nu);
                smiles__ring_solution_free(&S);
            }
        }
        smiles__ring_local_free(&L);
    }
    qsort(sssr, (size_t)k, sizeof(int), rt_cmp_int);
    *nu_out = nu_t; *rc_out = (int)rc_t; *urf_out = urf_t; *nsssr = k;
    smiles__ring_systems_free(&s);
    free(twin); free(rank); free(loc);
    smiles_graph_free(g);
    return ok;
}

static void test_solver_table(void) {
    for (int c = 0; c < RT_TABLE_LEN; c++) {
        const RtCase* t = &RT_TABLE[c];
        int nu, rc, urf, sssr[64], ns;
        bool ok = solve_totals(t->smiles, &nu, &rc, &urf, sssr, &ns);
        RT_CHECK(ok, "%s: solver ok", t->name);
        if (!ok) continue;
        RT_CHECK(nu == t->nu, "%s: nu %d (expected %d)", t->name, nu, t->nu);
        RT_CHECK(rc == t->rc, "%s: relevant cycles %d (expected %d)", t->name, rc, t->rc);
        RT_CHECK(urf == t->urf, "%s: URFs %d (expected %d)", t->name, urf, t->urf);
        RT_CHECK(ns == t->nu && memcmp(sssr, t->sssr, (size_t)ns * sizeof(int)) == 0,
                 "%s: SSSR sizes", t->name);
    }
}
```

- [ ] **Step 2: Ver falhar**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: erro de compilação (`SmilesRingLocal` desconhecido), `exit=2`.

- [ ] **Step 3: Implementar a visão local e a BFS**

```c
/* One ring system with local vertex ids in canonical (rank, global index)
 * order, local CSR with neighbours ascending, and all-pairs shortest-path
 * data (filled by smiles__ring_local_apsp). */
typedef struct {
    int n, m, words;          /* vertices, edges, 64-bit words per edge bitset */
    int* gv;                  /* [n] global atom */
    int* ge;                  /* [m] global canonical slot */
    int* eu; int* ev;         /* [m] local endpoints */
    int* row; int* col; int* eid;  /* local CSR: [n+1], [2m], [2m] */
    int* pos;                 /* [n] Vismara order position (degree, local id) */
    int* dist; int* pred;     /* [n*n] row r = BFS from root r */
    unsigned char* reach;     /* [n*n] v in V_r (shortest path through vertices before r) */
    double* npath;            /* [n*n] shortest paths r -> v inside the restricted DAG */
    int* queue; unsigned char* color; int* mark; int* stack; int* cand;  /* [n] scratch */
    int stamp;
} SmilesRingLocal;

void smiles__ring_local_free(SmilesRingLocal* L) {
    SMILES_FREE(L->gv); SMILES_FREE(L->ge); SMILES_FREE(L->eu); SMILES_FREE(L->ev);
    SMILES_FREE(L->row); SMILES_FREE(L->col); SMILES_FREE(L->eid); SMILES_FREE(L->pos);
    SMILES_FREE(L->dist); SMILES_FREE(L->pred); SMILES_FREE(L->reach); SMILES_FREE(L->npath);
    SMILES_FREE(L->queue); SMILES_FREE(L->color); SMILES_FREE(L->mark);
    SMILES_FREE(L->stack); SMILES_FREE(L->cand);
    memset(L, 0, sizeof(*L));
}

typedef struct {
    const int* rank;
} SmilesRingRankCtx;

static int smiles__ring_cmp_global(int a, int b, const void* ctx) {
    const int* rank = ((const SmilesRingRankCtx*)ctx)->rank;
    int ra = rank ? rank[a] : 0, rb = rank ? rank[b] : 0;
    if (ra != rb) return ra < rb ? -1 : 1;
    return (a > b) - (a < b);
}

static int smiles__ring_cmp_pos(int a, int b, const void* ctx) {
    const int* row = (const int*)ctx;
    int da = row[a + 1] - row[a], db = row[b + 1] - row[b];
    if (da != db) return da < db ? -1 : 1;
    return (a > b) - (a < b);
}

/**
 * Local view of one ring system. Local ids follow (WL rank, global index), so
 * every later tie-break by local id is a canonical tie-break.
 * @return false on allocation failure (L freed)
 * @complexity O(m log m)
 */
bool smiles__ring_local_build(const SmilesGraph* g, const int* sys_edges, int m,
                              const int* rank, int* loc, SmilesRingLocal* L) {
    memset(L, 0, sizeof(*L));
    L->m = m;
    L->words = (m + 63) / 64;
    int* verts = (int*)SMILES_MALLOC((size_t)(2 * m + 1) * sizeof(int));
    int* tmp = (int*)SMILES_MALLOC((size_t)(2 * m + 1) * sizeof(int));
    L->ge = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    L->eu = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    L->ev = (int*)SMILES_MALLOC((size_t)m * sizeof(int));
    if (!verts || !tmp || !L->ge || !L->eu || !L->ev) goto fail;
    int nv = 0;
    for (int k = 0; k < m; k++) {
        int e = sys_edges[k];
        int ends[2] = { smiles__ring_slot_src(g, e), g->col_indices[e] };
        for (int t = 0; t < 2; t++) {
            if (loc[ends[t]] == -1) { loc[ends[t]] = 0; verts[nv++] = ends[t]; }
        }
    }
    SmilesRingRankCtx rctx = { rank };
    smiles__ring_sort(verts, tmp, nv, smiles__ring_cmp_global, &rctx);
    for (int i = 0; i < nv; i++) loc[verts[i]] = i;
    L->n = nv;
    L->gv = verts;
    verts = NULL;
    L->row = (int*)SMILES_CALLOC((size_t)nv + 1, sizeof(int));
    L->col = (int*)SMILES_MALLOC((size_t)(2 * m) * sizeof(int));
    L->eid = (int*)SMILES_MALLOC((size_t)(2 * m) * sizeof(int));
    L->pos = (int*)SMILES_MALLOC((size_t)nv * sizeof(int));
    int* fill = (int*)SMILES_MALLOC(((size_t)nv + 1) * sizeof(int));
    if (!L->row || !L->col || !L->eid || !L->pos || !fill) { SMILES_FREE(fill); goto fail; }
    for (int k = 0; k < m; k++) {
        int e = sys_edges[k];
        int u = loc[smiles__ring_slot_src(g, e)], v = loc[g->col_indices[e]];
        L->ge[k] = e; L->eu[k] = u; L->ev[k] = v;
        L->row[u + 1]++; L->row[v + 1]++;
    }
    for (int i = 0; i < nv; i++) L->row[i + 1] += L->row[i];
    for (int i = 0; i < nv; i++) fill[i] = L->row[i];
    for (int k = 0; k < m; k++) {
        int u = L->eu[k], v = L->ev[k];
        L->col[fill[u]] = v; L->eid[fill[u]++] = k;
        L->col[fill[v]] = u; L->eid[fill[v]++] = k;
    }
    SMILES_FREE(fill);
    /* neighbours ascending by local id (= canonical order); degrees are small */
    for (int i = 0; i < nv; i++) {
        for (int a = L->row[i] + 1; a < L->row[i + 1]; a++) {
            int c = L->col[a], d = L->eid[a], b = a;
            while (b > L->row[i] && L->col[b - 1] > c) {
                L->col[b] = L->col[b - 1]; L->eid[b] = L->eid[b - 1]; b--;
            }
            L->col[b] = c; L->eid[b] = d;
        }
    }
    for (int i = 0; i < nv; i++) tmp[i] = i;
    smiles__ring_sort(tmp, tmp + nv, nv, smiles__ring_cmp_pos, L->row);
    for (int i = 0; i < nv; i++) L->pos[tmp[i]] = i;
    for (int i = 0; i < nv; i++) loc[L->gv[i]] = -1;
    SMILES_FREE(tmp);
    return true;
fail:
    if (verts) {
        for (int i = 0; i < nv; i++) loc[verts[i]] = -1;
    } else if (L->gv) {
        for (int i = 0; i < L->n; i++) loc[L->gv[i]] = -1;
    }
    SMILES_FREE(verts);
    SMILES_FREE(tmp);
    smiles__ring_local_free(L);
    return false;
}
```

Nota: `smiles__ring_sort(tmp, tmp + nv, ...)` usa a segunda metade de `tmp` (que tem `2m+1 >= 2*nv` posições, pois num sistema com ciclo `m >= nv`) como área temporária.

```c
/* Local edge id of the bond a-b, or -1. */
static int smiles__ring_edge_between(const SmilesRingLocal* L, int a, int b) {
    for (int k = L->row[a]; k < L->row[a + 1]; k++) {
        if (L->col[k] == b) return L->eid[k];
    }
    return -1;
}

/**
 * Two-pass BFS from root r, exactly as RingDecomposerLib's RDL_findpaths:
 * pass 1 visits only vertices before r in the Vismara order and marks them
 * reachable; pass 2 visits everything and un-marks a vertex whose distance
 * shrinks (it is not in V_r), keeping the pass-1 predecessor otherwise.
 * Then counts shortest paths in the DAG {z -> y : (z == r or reach[z]),
 * reach[y], dist[z] + 1 == dist[y]}.
 * @complexity O(n + m)
 */
void smiles__ring_bfs_root(const SmilesRingLocal* L, int r, int* dist, int* pred,
                           unsigned char* reach, double* npath, int* queue,
                           unsigned char* color) {
    int n = L->n, t = 0;
    for (int j = 0; j < n; j++) { dist[j] = INT_MAX; pred[j] = -1; reach[j] = 0; }
    for (int run = 1; run <= 2; run++) {
        int h = 0;
        t = 0;
        for (int j = 0; j < n; j++) color[j] = 0;
        dist[r] = 0; pred[r] = r; color[r] = 1; queue[t++] = r;
        while (h < t) {
            int w = queue[h++];
            for (int k = L->row[w]; k < L->row[w + 1]; k++) {
                int j = L->col[k];
                if (run == 1 && L->pos[j] >= L->pos[r]) continue;
                if (color[j]) continue;
                if (run == 2 && dist[w] + 1 < dist[j]) { reach[j] = 0; pred[j] = w; }
                if (run == 1) pred[j] = w;
                if (dist[j] > dist[w] + 1) dist[j] = dist[w] + 1;
                color[j] = 1;
                queue[t++] = j;
                if (run == 1) reach[j] = 1;
            }
        }
    }
    for (int j = 0; j < n; j++) npath[j] = 0.0;
    npath[r] = 1.0;
    for (int h = 1; h < t; h++) {   /* pass-2 queue: nondecreasing distance */
        int y = queue[h];
        if (!reach[y]) continue;
        double s = 0.0;
        for (int k = L->row[y]; k < L->row[y + 1]; k++) {
            int z = L->col[k];
            if ((z == r || reach[z]) && dist[z] + 1 == dist[y]) s += npath[z];
        }
        npath[y] = s;
    }
}

/* Allocate the APSP matrices and scratch, then run every root. */
static bool smiles__ring_local_apsp(SmilesRingLocal* L) {
    size_t n = (size_t)L->n;
    L->dist = (int*)SMILES_MALLOC(n * n * sizeof(int));
    L->pred = (int*)SMILES_MALLOC(n * n * sizeof(int));
    L->reach = (unsigned char*)SMILES_MALLOC(n * n);
    L->npath = (double*)SMILES_MALLOC(n * n * sizeof(double));
    L->queue = (int*)SMILES_MALLOC(n * sizeof(int));
    L->color = (unsigned char*)SMILES_MALLOC(n);
    L->mark = (int*)SMILES_CALLOC(n, sizeof(int));
    L->stack = (int*)SMILES_MALLOC(n * sizeof(int));
    L->cand = (int*)SMILES_MALLOC(n * sizeof(int));
    if (!L->dist || !L->pred || !L->reach || !L->npath || !L->queue || !L->color ||
        !L->mark || !L->stack || !L->cand) return false;
    L->stamp = 0;
    for (int r = 0; r < L->n; r++) {
        smiles__ring_bfs_root(L, r, L->dist + (size_t)r * n, L->pred + (size_t)r * n,
                              L->reach + (size_t)r * n, L->npath + (size_t)r * n,
                              L->queue, L->color);
    }
    return true;
}

/* P(r, y) and P(r, z) (predecessor paths) meet only at r. */
static bool smiles__ring_share_only_root(SmilesRingLocal* L, const int* pred, int r, int y, int z) {
    int s = ++L->stamp;
    for (int a = y;; a = pred[a]) { L->mark[a] = s; if (a == r) break; }
    for (int b = z; b != r; b = pred[b]) {
        if (L->mark[b] == s) return false;
    }
    return true;
}

static void smiles__ring_set_bit(uint64_t* bits, int e) {
    bits[e >> 6] |= (uint64_t)1 << (e & 63);
}

/* Edges of the predecessor path r -> v. */
static void smiles__ring_set_path(const SmilesRingLocal* L, const int* pred, int r, int v, uint64_t* bits) {
    while (v != r) {
        int p = pred[v];
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, v));
        v = p;
    }
}

/* Every edge of every DAG path r -> v (the family's U_r part). */
static void smiles__ring_dag_edges(SmilesRingLocal* L, const int* dist, const unsigned char* reach,
                                   int r, int v, uint64_t* bits) {
    int s = ++L->stamp, sp = 0;
    L->stack[sp++] = v;
    L->mark[v] = s;
    while (sp > 0) {
        int y = L->stack[--sp];
        if (y == r) continue;
        for (int k = L->row[y]; k < L->row[y + 1]; k++) {
            int z = L->col[k];
            if ((z == r || reach[z]) && dist[z] + 1 == dist[y]) {
                smiles__ring_set_bit(bits, L->eid[k]);
                if (L->mark[z] != s) { L->mark[z] = s; L->stack[sp++] = z; }
            }
        }
    }
}
```

- [ ] **Step 4: Implementar famílias, relevância, URFs e SSSR**

```c
/* A Vismara cycle family (local ids). x = -1 for odd families. */
typedef struct {
    int r, p, q, x, weight;
    int urf;      /* URF id inside the system; -1 if not relevant */
    double rc;    /* relevant cycles in the family (relevant families only) */
} SmilesRingFamily;

typedef struct {
    SmilesRingFamily* fam; int nfam, capfam;
    uint64_t* proto; int capproto;   /* nfam * words: prototype edge bitsets */
    uint64_t* uni;                   /* nfam * words: union of all family edges */
    int num_urfs;
    int* sssr; int nsssr;            /* chosen family indices (minimum basis) */
} SmilesRingSolution;

void smiles__ring_solution_free(SmilesRingSolution* S) {
    SMILES_FREE(S->fam); SMILES_FREE(S->proto); SMILES_FREE(S->uni); SMILES_FREE(S->sssr);
    memset(S, 0, sizeof(*S));
}

static bool smiles__ring_add_family(SmilesRingLocal* L, SmilesRingSolution* S,
                                    int r, int p, int q, int x) {
    bool ok = true;
    int W = L->words;
    SMILES_RING_RESERVE(S->fam, S->capfam, S->nfam + 1, ok);
    SMILES_RING_RESERVE(S->proto, S->capproto, (S->nfam + 1) * W, ok);
    if (!ok) return false;
    const int* pred = L->pred + (size_t)r * (size_t)L->n;
    const int* dist = L->dist + (size_t)r * (size_t)L->n;
    uint64_t* bits = S->proto + (size_t)S->nfam * (size_t)W;
    memset(bits, 0, (size_t)W * sizeof(uint64_t));
    smiles__ring_set_path(L, pred, r, p, bits);
    smiles__ring_set_path(L, pred, r, q, bits);
    SmilesRingFamily* f = &S->fam[S->nfam++];
    f->r = r; f->p = p; f->q = q; f->x = x; f->urf = -1; f->rc = 0.0;
    if (x < 0) {
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, q));
        f->weight = dist[p] + dist[q] + 1;
    } else {
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, p, x));
        smiles__ring_set_bit(bits, smiles__ring_edge_between(L, q, x));
        f->weight = dist[p] + dist[q] + 2;
    }
    return true;
}

/* Vismara (1997) families, following RingDecomposerLib's RDL_vismara. */
static bool smiles__ring_vismara(SmilesRingLocal* L, SmilesRingSolution* S) {
    size_t n = (size_t)L->n;
    for (int r = 0; r < L->n; r++) {
        const int* dist = L->dist + (size_t)r * n;
        const int* pred = L->pred + (size_t)r * n;
        const unsigned char* reach = L->reach + (size_t)r * n;
        for (int y = 0; y < L->n; y++) {
            if (!reach[y]) continue;
            int nc = 0;
            for (int k = L->row[y]; k < L->row[y + 1]; k++) {
                int z = L->col[k];
                if (!reach[z]) continue;
                if (dist[z] + 1 == dist[y]) {
                    L->cand[nc++] = z;
                } else if (dist[z] != dist[y] + 1 && L->pos[z] < L->pos[y] &&
                           smiles__ring_share_only_root(L, pred, r, y, z)) {
                    if (!smiles__ring_add_family(L, S, r, y, z, -1)) return false;
                }
            }
            for (int i = 0; i < nc; i++) {
                for (int j = i + 1; j < nc; j++) {
                    if (smiles__ring_share_only_root(L, pred, r, L->cand[i], L->cand[j]) &&
                        !smiles__ring_add_family(L, S, r, L->cand[i], L->cand[j], y)) return false;
                }
            }
        }
    }
    return true;
}

static int smiles__ring_cmp_weight(int a, int b, const void* ctx) {
    const SmilesRingFamily* f = (const SmilesRingFamily*)ctx;
    return (f[a].weight > f[b].weight) - (f[a].weight < f[b].weight);
}

static bool smiles__ring_is_zero(const uint64_t* v, int W) {
    for (int w = 0; w < W; w++) if (v[w]) return false;
    return true;
}

static int smiles__ring_low_bit(const uint64_t* v, int W) {
    for (int w = 0; w < W; w++) {
        if (v[w]) {
            int b = 0;
            uint64_t x = v[w];
            while (!(x & 1)) { x >>= 1; b++; }
            return w * 64 + b;
        }
    }
    return -1;
}

/* Reduce v by basis rows [a, b): rows have distinct pivots and row k is zero
 * at the pivots of all earlier rows, so the result is the canonical
 * representative of v modulo span(rows[a, b)) when a == 0. */
static void smiles__ring_reduce(uint64_t* v, const uint64_t* rows, const int* piv, int a, int b, int W) {
    for (int k = a; k < b; k++) {
        if ((v[piv[k] >> 6] >> (piv[k] & 63)) & 1) {
            const uint64_t* row = rows + (size_t)k * (size_t)W;
            for (int w = 0; w < W; w++) v[w] ^= row[w];
        }
    }
}

static int smiles__ring_uf_find(int* uf, int a) {
    while (uf[a] != a) { uf[a] = uf[uf[a]]; a = uf[a]; }
    return a;
}

/* SSSR candidate keys: sorted atom ranks, sorted edge rank pairs, sorted
 * global slots, compared in that order (all families have equal weight when
 * compared, so keys have equal length). */
typedef struct {
    const SmilesRingFamily* fam;
    const int* key;
    const int* key_off;
} SmilesRingKeyCtx;

static int smiles__ring_cmp_cand(int a, int b, const void* ctx) {
    const SmilesRingKeyCtx* c = (const SmilesRingKeyCtx*)ctx;
    if (c->fam[a].weight != c->fam[b].weight) return c->fam[a].weight < c->fam[b].weight ? -1 : 1;
    const int* ka = c->key + c->key_off[a];
    const int* kb = c->key + c->key_off[b];
    int len = 4 * c->fam[a].weight;
    for (int i = 0; i < len; i++) {
        if (ka[i] != kb[i]) return ka[i] < kb[i] ? -1 : 1;
    }
    return (a > b) - (a < b);
}

/**
 * Relevant cycle families, URFs and an SSSR for one ring system with nu >= 2.
 * Relevance and the URF relation follow RingDecomposerLib's
 * RDL_checkDependencies / RDL_checkEdges / RDL_findTransitiveClosure.
 * @return false on allocation failure or internal inconsistency
 * @complexity O(n (n + m)) BFS + O(F * nu * m / 64) elimination, F = families
 */
bool smiles__ring_solve(SmilesRingLocal* L, int nu, const int* rank, SmilesRingSolution* S) {
    memset(S, 0, sizeof(*S));
    int W = L->words, F = 0;
    uint64_t* basis = NULL; int* piv = NULL; uint64_t* red = NULL; int* relfam = NULL;
    uint64_t* tmpv = NULL; int* uf = NULL; int* pairs = NULL; int npairs = 0, cappairs = 0;
    int* idx = NULL; int* tmpi = NULL; int* key = NULL; int* key_off = NULL; int* urf_of = NULL;
    int* ktmp = NULL;   /* sort area for per-cycle keys (ring size <= m) */
    SmilesRingFamily* fam2 = NULL; uint64_t* proto2 = NULL;
    bool ok = smiles__ring_local_apsp(L) && smiles__ring_vismara(L, S);
    if (!ok) goto done;
    F = S->nfam;

    /* stable sort of families by weight */
    idx = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    tmpi = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    fam2 = (SmilesRingFamily*)SMILES_MALLOC(((size_t)F + 1) * sizeof(SmilesRingFamily));
    proto2 = (uint64_t*)SMILES_MALLOC(((size_t)F * (size_t)W + 1) * sizeof(uint64_t));
    if (!idx || !tmpi || !fam2 || !proto2) { ok = false; goto done; }
    for (int i = 0; i < F; i++) idx[i] = i;
    smiles__ring_sort(idx, tmpi, F, smiles__ring_cmp_weight, S->fam);
    for (int i = 0; i < F; i++) {
        fam2[i] = S->fam[idx[i]];
        memcpy(proto2 + (size_t)i * (size_t)W, S->proto + (size_t)idx[i] * (size_t)W,
               (size_t)W * sizeof(uint64_t));
    }
    SMILES_FREE(S->fam); S->fam = fam2; S->capfam = F; fam2 = NULL;
    SMILES_FREE(S->proto); S->proto = proto2; S->capproto = F * W; proto2 = NULL;

    /* relevance (B<) and URF condition (iii) candidates (B=) */
    basis = (uint64_t*)SMILES_MALLOC(((size_t)nu * (size_t)W + 1) * sizeof(uint64_t));
    piv = (int*)SMILES_MALLOC(((size_t)nu + 1) * sizeof(int));
    red = (uint64_t*)SMILES_MALLOC(((size_t)F * (size_t)W + 1) * sizeof(uint64_t));
    relfam = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    tmpv = (uint64_t*)SMILES_MALLOC(((size_t)W + 1) * sizeof(uint64_t));
    uf = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    S->uni = (uint64_t*)SMILES_CALLOC((size_t)F * (size_t)W + 1, sizeof(uint64_t));
    if (!basis || !piv || !red || !relfam || !tmpv || !uf || !S->uni) { ok = false; goto done; }
    int nrows = 0, nrel = 0;
    for (int g0 = 0, g1; g0 < F; g0 = g1) {
        g1 = g0;
        while (g1 < F && S->fam[g1].weight == S->fam[g0].weight) g1++;
        int smaller = nrows, rel0 = nrel;
        for (int i = g0; i < g1; i++) {
            uint64_t* v = red + (size_t)nrel * (size_t)W;
            memcpy(v, S->proto + (size_t)i * (size_t)W, (size_t)W * sizeof(uint64_t));
            smiles__ring_reduce(v, basis, piv, 0, smaller, W);
            if (smiles__ring_is_zero(v, W)) continue;          /* not relevant */
            S->fam[i].urf = 0;                                  /* relevant (id set below) */
            uf[i] = i;
            relfam[nrel++] = i;
            memcpy(tmpv, v, (size_t)W * sizeof(uint64_t));
            smiles__ring_reduce(tmpv, basis, piv, smaller, nrows, W);
            if (smiles__ring_is_zero(tmpv, W)) {
                for (int k = rel0; k < nrel - 1; k++) {
                    if (memcmp(v, red + (size_t)k * (size_t)W, (size_t)W * sizeof(uint64_t)) == 0) {
                        SMILES_RING_RESERVE(pairs, cappairs, npairs * 2 + 2, ok);
                        if (!ok) goto done;
                        pairs[2 * npairs] = i;
                        pairs[2 * npairs + 1] = relfam[k];
                        npairs++;
                    }
                }
            } else {
                if (nrows >= nu) { ok = false; goto done; }   /* impossible for a valid system */
                memcpy(basis + (size_t)nrows * (size_t)W, tmpv, (size_t)W * sizeof(uint64_t));
                piv[nrows] = smiles__ring_low_bit(tmpv, W);
                nrows++;
            }
        }
    }
    if (nrows != nu) { ok = false; goto done; }

    /* family edge unions, cycle counts */
    for (int i = 0; i < F; i++) {
        SmilesRingFamily* f = &S->fam[i];
        if (f->urf < 0) continue;
        const int* dist = L->dist + (size_t)f->r * (size_t)L->n;
        const unsigned char* reach = L->reach + (size_t)f->r * (size_t)L->n;
        const double* np = L->npath + (size_t)f->r * (size_t)L->n;
        uint64_t* u = S->uni + (size_t)i * (size_t)W;
        smiles__ring_dag_edges(L, dist, reach, f->r, f->p, u);
        smiles__ring_dag_edges(L, dist, reach, f->r, f->q, u);
        if (f->x < 0) {
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->p, f->q));
        } else {
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->p, f->x));
            smiles__ring_set_bit(u, smiles__ring_edge_between(L, f->q, f->x));
        }
        f->rc = np[f->p] * np[f->q];
    }

    /* URF condition (ii): shared edge on the family edge unions */
    for (int k = 0; k < npairs; k++) {
        int a = pairs[2 * k], b = pairs[2 * k + 1];
        const uint64_t* ua = S->uni + (size_t)a * (size_t)W;
        const uint64_t* ub = S->uni + (size_t)b * (size_t)W;
        bool shared = false;
        for (int w = 0; w < W && !shared; w++) shared = (ua[w] & ub[w]) != 0;
        if (shared) {
            int ra = smiles__ring_uf_find(uf, a), rb = smiles__ring_uf_find(uf, b);
            if (ra != rb) { if (ra < rb) uf[rb] = ra; else uf[ra] = rb; }
        }
    }
    urf_of = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
    if (!urf_of) { ok = false; goto done; }
    for (int i = 0; i < F; i++) urf_of[i] = -1;
    S->num_urfs = 0;
    for (int i = 0; i < F; i++) {
        if (S->fam[i].urf < 0) continue;
        int root = smiles__ring_uf_find(uf, i);
        if (urf_of[root] < 0) urf_of[root] = S->num_urfs++;
        S->fam[i].urf = urf_of[root];
    }

    /* SSSR: greedy over relevant prototypes in canonical order */
    {
        int nc = 0, total = 0;
        for (int i = 0; i < F; i++) if (S->fam[i].urf >= 0) { idx[nc++] = i; total += 4 * S->fam[i].weight; }
        key = (int*)SMILES_MALLOC(((size_t)total + 1) * sizeof(int));
        key_off = (int*)SMILES_MALLOC(((size_t)F + 1) * sizeof(int));
        ktmp = (int*)SMILES_MALLOC((2 * (size_t)L->m + 2) * sizeof(int));
        S->sssr = (int*)SMILES_MALLOC(((size_t)nu + 1) * sizeof(int));
        if (!key || !key_off || !ktmp || !S->sssr) { ok = false; goto done; }
        int off = 0;
        for (int c = 0; c < nc; c++) {
            int i = idx[c], w = S->fam[i].weight, na = 0, ne = 0;
            int* kk = key + off;
            int* atoms = kk;                 /* w ranks */
            int* epairs = kk + w;            /* 2w ints */
            int* slots = kk + 3 * w;         /* w slots */
            const uint64_t* bits = S->proto + (size_t)i * (size_t)W;
            int s = ++L->stamp;
            for (int e = 0; e < L->m; e++) {
                if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
                int a = L->eu[e], b = L->ev[e];
                int ra = rank ? rank[L->gv[a]] : 0, rb = rank ? rank[L->gv[b]] : 0;
                if (L->mark[a] != s) { L->mark[a] = s; atoms[na++] = ra; }
                if (L->mark[b] != s) { L->mark[b] = s; atoms[na++] = rb; }
                epairs[2 * ne] = ra < rb ? ra : rb;
                epairs[2 * ne + 1] = ra < rb ? rb : ra;
                slots[ne] = L->ge[e];
                ne++;
            }
            smiles__ring_sort(atoms, ktmp, na, smiles__ring_cmp_int, NULL);
            /* sort edge pairs lexicographically: insertion sort on pairs */
            for (int a = 1; a < ne; a++) {
                int x0 = epairs[2 * a], x1 = epairs[2 * a + 1], b = a;
                while (b > 0 && (epairs[2 * (b - 1)] > x0 ||
                                 (epairs[2 * (b - 1)] == x0 && epairs[2 * (b - 1) + 1] > x1))) {
                    epairs[2 * b] = epairs[2 * (b - 1)];
                    epairs[2 * b + 1] = epairs[2 * (b - 1) + 1];
                    b--;
                }
                epairs[2 * b] = x0; epairs[2 * b + 1] = x1;
            }
            smiles__ring_sort(slots, ktmp, ne, smiles__ring_cmp_int, NULL);
            key_off[i] = off;
            off += 4 * w;
        }
        SmilesRingKeyCtx kc = { S->fam, key, key_off };
        smiles__ring_sort(idx, tmpi, nc, smiles__ring_cmp_cand, &kc);
        int rows2 = 0;
        for (int c = 0; c < nc && rows2 < nu; c++) {
            int i = idx[c];
            memcpy(tmpv, S->proto + (size_t)i * (size_t)W, (size_t)W * sizeof(uint64_t));
            /* `basis`/`piv` are reused as the fresh SSSR basis (rows2 starts at 0) */
            smiles__ring_reduce(tmpv, basis, piv, 0, rows2, W);
            if (smiles__ring_is_zero(tmpv, W)) continue;
            memcpy(basis + (size_t)rows2 * (size_t)W, tmpv, (size_t)W * sizeof(uint64_t));
            piv[rows2] = smiles__ring_low_bit(tmpv, W);
            rows2++;
            S->sssr[S->nsssr++] = i;
        }
        if (S->nsssr != nu) ok = false;
    }

done:
    SMILES_FREE(basis); SMILES_FREE(piv); SMILES_FREE(red); SMILES_FREE(relfam);
    SMILES_FREE(tmpv); SMILES_FREE(uf); SMILES_FREE(pairs); SMILES_FREE(idx);
    SMILES_FREE(tmpi); SMILES_FREE(key); SMILES_FREE(key_off); SMILES_FREE(urf_of);
    SMILES_FREE(ktmp);
    SMILES_FREE(fam2); SMILES_FREE(proto2);
    if (!ok) smiles__ring_solution_free(S);
    return ok;
}
```

```c
/* Ordered cycle from an edge bitset: start at the smallest local id (local ids
 * are canonical), continue to its smaller cycle neighbour. nb1/nb2: [n] scratch. */
void smiles__ring_cycle_order(const SmilesRingLocal* L, const uint64_t* bits,
                              int* out_local, int* nb1, int* nb2) {
    int start = -1, len = 0;
    for (int v = 0; v < L->n; v++) { nb1[v] = -1; nb2[v] = -1; }
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        int a = L->eu[e], b = L->ev[e];
        if (nb1[a] < 0) nb1[a] = b; else nb2[a] = b;
        if (nb1[b] < 0) nb1[b] = a; else nb2[b] = a;
        if (start < 0 || a < start) start = a;
        if (b < start) start = b;
    }
    int prev = -1, cur = start;
    do {
        out_local[len++] = cur;
        int next;
        if (prev < 0) next = nb1[cur] < nb2[cur] ? nb1[cur] : nb2[cur];
        else next = (nb1[cur] == prev) ? nb2[cur] : nb1[cur];
        prev = cur;
        cur = next;
    } while (cur != start);
}
```

- [ ] **Step 5: Ver passar**

Run: `make test-ring-internal; echo "exit=$?"`
Expected: `all internal ring tests passed`, `exit=0`. Se algum caso da tabela falhar, **não** ajuste a tabela: use systematic-debugging comparando contra o oráculo da Task 11 (`benchmarks/ring_oracle/`), ou, antes dele existir, contra `python3 -c` com `FindRingFamilies` sobre o mesmo SMILES.

- [ ] **Step 6: Valgrind e commit**

Run: `make memcheck MEMCHECK_TESTS=test_ring_internal; echo "exit=$?"`
Expected: `exit=0`.

```bash
git add include/smiles.h tests/unit/test_ring_internal.c
git commit -m "feat(rings): Vismara families, relevance, URF relation and canonical SSSR per ring system"
```

---

### Task 6: Nova `smiles_detect_rings` (montagem) e remoção do código antigo

**Files:**
- Modify: `include/smiles.h` — remover do `/* ===== SSSR (Ring Perception) - DFS Helper ===== */` até o fim da `smiles_detect_rings` antiga (a `}` imediatamente antes de `/* ===== AROMATICITY DETECTION (Hückel Rule) ===== */`), inserindo a nova implementação no mesmo lugar (depois do bloco das Tasks 3–5); atualizar o comentário Doxygen da declaração de `smiles_detect_rings`.
- Modify: `tests/unit/test_rings.c`
- Modify: `Makefile` (`test-sssr-fused` novo, em `test:` e `MEMCHECK_TESTS`)

**Interfaces:**
- Consumes: tudo das Tasks 2–5.
- Produces: `smiles_detect_rings` preenchendo `ring_count`, `ring_sizes`, `ring_atoms`, `ring_pool` (SSSR ordenada) e `ring_info` (spec 4.2 + desvio da Task 2). Contrato mantido: `false` para `NULL` ou grafo sem átomos; `true` com `ring_info = NULL` para acíclicos.

- [ ] **Step 1: Testes que falham** (acrescentar a `test_rings.c` e chamar na `main`)

```c
static void test_table_public(void) {
    for (int c = 0; c < RT_TABLE_LEN; c++) {
        const RtCase* t = &RT_TABLE[c];
        SmilesGraph* g = smiles_parse_ex(t->smiles, SMILES_PARSE_DETECT_RINGS);
        RT_CHECK(g != NULL, "%s parses", t->name);
        if (!g) continue;
        RT_CHECK(g->ring_count == t->nu, "%s: ring_count %d (expected %d)", t->name, g->ring_count, t->nu);
        int sizes[64];
        for (int i = 0; i < g->ring_count && i < 64; i++) {
            sizes[i] = g->ring_sizes[i];
            RT_CHECK(rt_is_ordered_cycle(g, g->ring_atoms[i], g->ring_sizes[i]),
                     "%s: SSSR ring %d is an ordered cycle", t->name, i);
        }
        qsort(sizes, (size_t)g->ring_count, sizeof(int), rt_cmp_int);
        RT_CHECK(g->ring_count == t->nu && memcmp(sizes, t->sssr, (size_t)t->nu * sizeof(int)) == 0,
                 "%s: SSSR sizes", t->name);
        RT_CHECK(smiles_urf_count(g) == t->urf, "%s: %d URFs (expected %d)", t->name, smiles_urf_count(g), t->urf);
        double rc = 0;
        for (int u = 0; u < smiles_urf_count(g); u++) {
            const int* a; const int* b;
            int na = smiles_urf_atoms(g, u, &a), nb = smiles_urf_bonds(g, u, &b);
            RT_CHECK(na >= smiles_urf_size(g, u) && nb >= smiles_urf_size(g, u), "%s: URF %d covers a ring", t->name, u);
            for (int i = 1; i < na; i++) RT_CHECK(a[i - 1] < a[i], "%s: URF atoms ascending", t->name);
            rc += smiles_urf_cycle_count(g, u);
        }
        RT_CHECK((int)rc == t->rc, "%s: %d relevant cycles (expected %d)", t->name, (int)rc, t->rc);
        smiles_graph_free(g);
    }
}

static SmilesGraph* rings_of(const char* smi) {
    return smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
}

static void test_smallest_rings(void) {
    SmilesGraph* g = rings_of("c1ccc2ccccc2c1");
    for (int i = 0; i < 10; i++) RT_CHECK(smiles_atom_smallest_ring(g, i) == 6, "naphthalene atom %d in a 6-ring", i);
    RT_CHECK(smiles_bond_smallest_ring(g, 3, 8) == 6, "naphthalene fusion bond");
    smiles_graph_free(g);

    g = rings_of("C1Cc2ccc(cc2)CCc2ccc1cc2");
    RT_CHECK(smiles_atom_smallest_ring(g, 0) == 12, "paracyclophane CH2 in a 12-ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 2) == 6, "paracyclophane aromatic atom in a 6-ring");
    smiles_graph_free(g);

    g = rings_of("C1CCC2(C1)CCCCC2");
    const int* urfs;
    RT_CHECK(smiles_atom_smallest_ring(g, 3) == 5, "spiro atom smallest ring 5");
    RT_CHECK(smiles_atom_urfs(g, 3, &urfs) == 2, "spiro atom in two URFs");
    RT_CHECK(smiles_atom_smallest_ring(g, 5) == 6, "cyclohexane atom smallest ring 6");
    smiles_graph_free(g);

    g = rings_of("CC1CC1");
    RT_CHECK(smiles_atom_smallest_ring(g, 0) == 0, "methyl not in ring");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 1) == 0, "exocyclic bond is a bridge");
    RT_CHECK(smiles_bond_smallest_ring(g, 1, 2) == 3, "ring bond in a 3-ring");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 2) == -1, "not bonded");
    smiles_graph_free(g);

    g = rings_of("C1CC2CCC1CC2");
    RT_CHECK(smiles_atom_urfs(g, 2, &urfs) == 3, "bicyclooctane bridgehead in all three URFs");
    smiles_graph_free(g);
}

static void test_idempotent(void) {
    SmilesGraph* g = rings_of("C1CC2CCC1CC2");
    RT_CHECK(smiles_detect_rings(g) && smiles_detect_rings(g), "detect twice");
    RT_CHECK(g->ring_count == 2 && smiles_urf_count(g) == 3, "same result after re-detection");
    smiles_graph_free(g);
}

static void test_giant_ring_and_fragments(void) {
    int n = 100000;
    char* smi = (char*)malloc((size_t)n + 8);
    smi[0] = 'C'; smi[1] = '1';
    memset(smi + 2, 'C', (size_t)(n - 2));
    smi[n] = 'C'; smi[n + 1] = '1'; smi[n + 2] = '\0';
    SmilesGraph* g = rings_of(smi);
    RT_CHECK(g && g->ring_count == 1 && g->ring_sizes[0] == n, "100000-atom ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 50000) == n, "giant ring membership");
    smiles_graph_free(g);
    free(smi);
    g = rings_of("c1ccccc1.C1CC1.CCO");
    RT_CHECK(g && g->ring_count == 2 && smiles_urf_count(g) == 2, "two fragments with rings");
    RT_CHECK(smiles_atom_smallest_ring(g, 10) == 0, "ethanol atom acyclic");
    smiles_graph_free(g);
}
```

Makefile: alvo `test-sssr-fused` (compila `test_sssr_fused.c`), adicionado a `test:` e `test_sssr_fused` a `MEMCHECK_TESTS`.

- [ ] **Step 2: Ver falhar**

Run: `make test-rings; echo "exit=$?"`
Expected: falhas de `naphthalene: SSSR sizes`, `ring_count` de C34, URF count `0` etc. (código antigo ainda ativo), `exit=2`.

- [ ] **Step 3: Implementar a montagem**

```c
/* Dynamic arrays used while assembling the result. */
typedef struct { int* a; int n, cap; } SmilesRingIVec;
typedef struct { double* a; int n, cap; } SmilesRingDVec;

static bool smiles__ring_ipush(SmilesRingIVec* v, int x) {
    bool ok = true;
    SMILES_RING_RESERVE(v->a, v->cap, v->n + 1, ok);
    if (ok) v->a[v->n++] = x;
    return ok;
}

static bool smiles__ring_dpush(SmilesRingDVec* v, double x) {
    bool ok = true;
    SMILES_RING_RESERVE(v->a, v->cap, v->n + 1, ok);
    if (ok) v->a[v->n++] = x;
    return ok;
}

typedef struct {
    SmilesRingIVec sssr_size, sssr_atoms;
    SmilesRingIVec urf_size, urf_atom_ptr, urf_atoms, urf_bond_ptr, urf_bonds;
    SmilesRingDVec urf_rc;
    SmilesRingIVec rcf_urf, rcf_desc;
    SmilesRingIVec sys_ptr, sys_edges;
    int* atom_min;   /* [n] */
    int* edge_min;   /* [num_edges] */
    int* twin;
    int* scratch;    /* [3n + 4m + 4]: cycle walk (3n) or URF atoms + sort area (4m) */
} SmilesRingBuild;

static void smiles__ring_build_free(SmilesRingBuild* B) {
    SmilesRingIVec* iv[] = { &B->sssr_size, &B->sssr_atoms, &B->urf_size, &B->urf_atom_ptr,
                             &B->urf_atoms, &B->urf_bond_ptr, &B->urf_bonds, &B->rcf_urf,
                             &B->rcf_desc, &B->sys_ptr, &B->sys_edges };
    for (size_t i = 0; i < sizeof(iv) / sizeof(iv[0]); i++) SMILES_FREE(iv[i]->a);
    SMILES_FREE(B->urf_rc.a);
    SMILES_FREE(B->atom_min); SMILES_FREE(B->edge_min); SMILES_FREE(B->twin); SMILES_FREE(B->scratch);
    memset(B, 0, sizeof(*B));
}

static void smiles__ring_min(int* slot, int w) {
    if (*slot == 0 || w < *slot) *slot = w;
}

/* Append one URF given its edge bitset (local), size and cycle count. */
static bool smiles__ring_emit_urf(SmilesRingBuild* B, const SmilesGraph* g, const SmilesRingLocal* L,
                                  const uint64_t* bits, int size, double rc) {
    int* tmp = B->scratch;            /* 2 * edges endpoints + equal sort area */
    int na = 0, start_b = B->urf_bonds.n;
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        if (!smiles__ring_ipush(&B->urf_bonds, L->ge[e])) return false;
        tmp[na++] = L->gv[L->eu[e]];
        tmp[na++] = L->gv[L->ev[e]];
    }
    int nb = B->urf_bonds.n - start_b;
    smiles__ring_sort(B->urf_bonds.a + start_b, tmp + na, nb, smiles__ring_cmp_int, NULL);
    smiles__ring_sort(tmp, tmp + na, na, smiles__ring_cmp_int, NULL);
    for (int i = 0; i < na; i++) {
        if (i == 0 || tmp[i] != tmp[i - 1]) {
            if (!smiles__ring_ipush(&B->urf_atoms, tmp[i])) return false;
        }
    }
    (void)g;
    return smiles__ring_ipush(&B->urf_size, size) &&
           smiles__ring_ipush(&B->urf_atom_ptr, B->urf_atoms.n) &&
           smiles__ring_ipush(&B->urf_bond_ptr, B->urf_bonds.n) &&
           smiles__ring_dpush(&B->urf_rc, rc);
}

static bool smiles__ring_emit_sssr(SmilesRingBuild* B, const SmilesRingLocal* L, const uint64_t* bits, int size) {
    int* order = B->scratch;          /* n */
    int* nb1 = B->scratch + L->n;     /* n */
    int* nb2 = B->scratch + 2 * L->n; /* n */
    smiles__ring_cycle_order(L, bits, order, nb1, nb2);
    if (!smiles__ring_ipush(&B->sssr_size, size)) return false;
    for (int i = 0; i < size; i++) {
        if (!smiles__ring_ipush(&B->sssr_atoms, L->gv[order[i]])) return false;
    }
    return true;
}

static bool smiles__ring_emit_family(SmilesRingBuild* B, int sys, int urf, int r, int p, int q, int x, int w) {
    return smiles__ring_ipush(&B->rcf_urf, urf) && smiles__ring_ipush(&B->rcf_desc, sys) &&
           smiles__ring_ipush(&B->rcf_desc, r) && smiles__ring_ipush(&B->rcf_desc, p) &&
           smiles__ring_ipush(&B->rcf_desc, q) && smiles__ring_ipush(&B->rcf_desc, x) &&
           smiles__ring_ipush(&B->rcf_desc, w);
}

/* Update smallest-ring tables from a local edge bitset of cycles of size w. */
static void smiles__ring_mark_min(SmilesRingBuild* B, const SmilesRingLocal* L, const uint64_t* bits, int w) {
    for (int e = 0; e < L->m; e++) {
        if (!((bits[e >> 6] >> (e & 63)) & 1)) continue;
        int slot = L->ge[e];
        smiles__ring_min(&B->edge_min[slot], w);
        smiles__ring_min(&B->edge_min[B->twin[slot]], w);
        smiles__ring_min(&B->atom_min[L->gv[L->eu[e]]], w);
        smiles__ring_min(&B->atom_min[L->gv[L->ev[e]]], w);
    }
}

/* Pack the builders into one SmilesRingInfo block plus the SSSR arrays. */
static bool smiles__ring_pack(SmilesGraph* graph, SmilesRingBuild* B, int num_systems, const int* rank) {
    int n = graph->num_atoms, E2 = graph->num_edges;
    int U = B->urf_size.n, A = B->urf_atoms.n, Bn = B->urf_bonds.n, F = B->rcf_urf.n;
    int S = num_systems, SE = B->sys_edges.n, R = B->sssr_size.n;
    size_t off = sizeof(SmilesRingInfo);
    off = (off + sizeof(double) - 1) / sizeof(double) * sizeof(double);
    size_t dbl_off = off;
    off += (size_t)U * sizeof(double);
    size_t nints = (size_t)U + (size_t)(U + 1) + (size_t)A + (size_t)(U + 1) + (size_t)Bn +
                   (size_t)(n + 1) + (size_t)A + (size_t)n + (size_t)E2 + (size_t)F +
                   6 * (size_t)F + (size_t)(S + 1) + (size_t)SE + (rank ? (size_t)n : 0);
    char* block = (char*)SMILES_MALLOC(off + nints * sizeof(int));
    int* ring_sizes = (int*)SMILES_MALLOC(((size_t)R + 1) * sizeof(int));
    int** ring_atoms = (int**)SMILES_MALLOC(((size_t)R + 1) * sizeof(int*));
    int* pool = (int*)SMILES_MALLOC(((size_t)B->sssr_atoms.n + 1) * sizeof(int));
    if (!block || !ring_sizes || !ring_atoms || !pool) {
        SMILES_FREE(block); SMILES_FREE(ring_sizes); SMILES_FREE(ring_atoms); SMILES_FREE(pool);
        return false;
    }
    SmilesRingInfo* ri = (SmilesRingInfo*)block;
    memset(ri, 0, sizeof(*ri));
    ri->urf_rc_count = (double*)(block + dbl_off);
    int* p = (int*)(block + off);
#define SMILES_RING_TAKE(field, count) do { ri->field = p; p += (count); } while (0)
    SMILES_RING_TAKE(urf_size, U);
    SMILES_RING_TAKE(urf_atom_ptr, U + 1);
    SMILES_RING_TAKE(urf_atoms, A);
    SMILES_RING_TAKE(urf_bond_ptr, U + 1);
    SMILES_RING_TAKE(urf_bonds, Bn);
    SMILES_RING_TAKE(atom_urf_ptr, n + 1);
    SMILES_RING_TAKE(atom_urfs, A);
    SMILES_RING_TAKE(atom_min_ring, n);
    SMILES_RING_TAKE(edge_min_ring, E2);
    SMILES_RING_TAKE(rcf_urf, F);
    SMILES_RING_TAKE(rcf_desc, 6 * F);
    SMILES_RING_TAKE(sys_edge_ptr, S + 1);
    SMILES_RING_TAKE(sys_edges, SE);
    if (rank) SMILES_RING_TAKE(atom_rank, n);
#undef SMILES_RING_TAKE
    ri->num_urfs = U;
    ri->num_rcfs = F;
    ri->num_systems = S;
    if (U) {
        memcpy(ri->urf_size, B->urf_size.a, (size_t)U * sizeof(int));
        memcpy(ri->urf_rc_count, B->urf_rc.a, (size_t)U * sizeof(double));
    }
    memcpy(ri->urf_atom_ptr, B->urf_atom_ptr.a, (size_t)(U + 1) * sizeof(int));
    memcpy(ri->urf_bond_ptr, B->urf_bond_ptr.a, (size_t)(U + 1) * sizeof(int));
    if (A) memcpy(ri->urf_atoms, B->urf_atoms.a, (size_t)A * sizeof(int));
    if (Bn) memcpy(ri->urf_bonds, B->urf_bonds.a, (size_t)Bn * sizeof(int));
    memcpy(ri->atom_min_ring, B->atom_min, (size_t)n * sizeof(int));
    memcpy(ri->edge_min_ring, B->edge_min, (size_t)E2 * sizeof(int));
    if (F) {
        memcpy(ri->rcf_urf, B->rcf_urf.a, (size_t)F * sizeof(int));
        memcpy(ri->rcf_desc, B->rcf_desc.a, (size_t)(6 * F) * sizeof(int));
    }
    memcpy(ri->sys_edge_ptr, B->sys_ptr.a, (size_t)(S + 1) * sizeof(int));
    if (SE) memcpy(ri->sys_edges, B->sys_edges.a, (size_t)SE * sizeof(int));
    if (rank) memcpy(ri->atom_rank, rank, (size_t)n * sizeof(int));
    /* inverse CSR atom -> URFs (URF ids ascending by construction) */
    for (int i = 0; i <= n; i++) ri->atom_urf_ptr[i] = 0;
    for (int k = 0; k < A; k++) ri->atom_urf_ptr[ri->urf_atoms[k] + 1]++;
    for (int i = 0; i < n; i++) ri->atom_urf_ptr[i + 1] += ri->atom_urf_ptr[i];
    {
        int* fillp = B->scratch;   /* n ints */
        for (int i = 0; i < n; i++) fillp[i] = ri->atom_urf_ptr[i];
        for (int u = 0; u < U; u++) {
            for (int k = ri->urf_atom_ptr[u]; k < ri->urf_atom_ptr[u + 1]; k++) {
                ri->atom_urfs[fillp[ri->urf_atoms[k]]++] = u;
            }
        }
    }
    int at = 0;
    for (int r = 0; r < R; r++) {
        ring_sizes[r] = B->sssr_size.a[r];
        ring_atoms[r] = pool + at;
        memcpy(pool + at, B->sssr_atoms.a + at, (size_t)ring_sizes[r] * sizeof(int));
        at += ring_sizes[r];
    }
    graph->ring_info = ri;
    graph->ring_count = R;
    graph->ring_sizes = ring_sizes;
    graph->ring_atoms = ring_atoms;
    graph->ring_pool = pool;
    return true;
}

/**
 * @brief Ring perception: SSSR, relevant cycles and Unique Ring Families
 * @complexity O(V + E) for acyclic graphs; per ring system with nu >= 2,
 *             O(n (n + m)) shortest paths + O(F nu m / 64) elimination
 */
bool smiles_detect_rings(SmilesGraph* graph) {
    if (!graph) return false;
    smiles__ring_clear(graph);
    int n = graph->num_atoms;
    if (n == 0) return false;
    if (!smiles__ring_is_simple(graph)) return false;
    int m = graph->num_edges / 2;
    if (m < n) {   /* only then can the graph be a forest */
        int c = smiles__ring_components(graph);
        if (c < 0) return false;
        if (m - n + c <= 0) return true;
    }
    SmilesRingBuild B;
    memset(&B, 0, sizeof(B));
    SmilesRingSystems sys = { 0, NULL, NULL };
    int* rank = NULL;
    int* loc = NULL;
    int* sys_nu = NULL;
    bool ok = true;
    B.twin = (int*)SMILES_MALLOC(((size_t)graph->num_edges + 1) * sizeof(int));
    B.atom_min = (int*)SMILES_CALLOC((size_t)n + 1, sizeof(int));
    B.edge_min = (int*)SMILES_CALLOC((size_t)graph->num_edges + 1, sizeof(int));
    B.scratch = (int*)SMILES_MALLOC((3 * (size_t)n + 4 * (size_t)m + 4) * sizeof(int));
    loc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!B.twin || !B.atom_min || !B.edge_min || !B.scratch || !loc) { ok = false; goto out; }
    for (int i = 0; i < n; i++) loc[i] = -1;
    smiles__ring_twins(graph, B.twin);
    if (!smiles__ring_decompose(graph, B.twin, &sys)) { ok = false; goto out; }

    /* nu per system; WL ranks only if some system has nu >= 2 */
    sys_nu = (int*)SMILES_MALLOC(((size_t)sys.num_systems + 1) * sizeof(int));
    if (!sys_nu) { ok = false; goto out; }
    bool need_rank = false;
    for (int s = 0; s < sys.num_systems; s++) {
        int nv = 0;
        for (int k = sys.edge_ptr[s]; k < sys.edge_ptr[s + 1]; k++) {
            int e = sys.edges[k];
            int ends[2] = { smiles__ring_slot_src(graph, e), graph->col_indices[e] };
            for (int t = 0; t < 2; t++) {
                if (loc[ends[t]] == -1) { loc[ends[t]] = s; B.scratch[nv++] = ends[t]; }
            }
        }
        for (int i = 0; i < nv; i++) loc[B.scratch[i]] = -1;
        sys_nu[s] = (sys.edge_ptr[s + 1] - sys.edge_ptr[s]) - nv + 1;
        if (sys_nu[s] >= 2) need_rank = true;
    }
    if (need_rank) {
        rank = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
        if (!rank || !smiles__ring_wl_ranks(graph, rank)) { ok = false; goto out; }
    }
    ok = smiles__ring_ipush(&B.sys_ptr, 0) && smiles__ring_ipush(&B.urf_atom_ptr, 0) &&
         smiles__ring_ipush(&B.urf_bond_ptr, 0);
    for (int s = 0; ok && s < sys.num_systems; s++) {
        int ms = sys.edge_ptr[s + 1] - sys.edge_ptr[s];
        for (int k = sys.edge_ptr[s]; ok && k < sys.edge_ptr[s + 1]; k++) ok = smiles__ring_ipush(&B.sys_edges, sys.edges[k]);
        ok = ok && smiles__ring_ipush(&B.sys_ptr, B.sys_edges.n);
        if (!ok) break;
        SmilesRingLocal L;
        if (!smiles__ring_local_build(graph, sys.edges + sys.edge_ptr[s], ms, rank, loc, &L)) { ok = false; break; }
        if (sys_nu[s] == 1) {
            uint64_t* all = (uint64_t*)SMILES_CALLOC((size_t)L.words + 1, sizeof(uint64_t));
            if (!all) { smiles__ring_local_free(&L); ok = false; break; }
            for (int e = 0; e < L.m; e++) smiles__ring_set_bit(all, e);
            int urf_id = B.urf_size.n;
            ok = smiles__ring_emit_urf(&B, graph, &L, all, ms, 1.0) &&
                 smiles__ring_emit_family(&B, s, urf_id, -1, -1, -1, -2, ms) &&
                 smiles__ring_emit_sssr(&B, &L, all, ms);
            if (ok) smiles__ring_mark_min(&B, &L, all, ms);
            SMILES_FREE(all);
        } else {
            SmilesRingSolution S;
            if (!smiles__ring_solve(&L, sys_nu[s], rank, &S)) { smiles__ring_local_free(&L); ok = false; break; }
            int base = B.urf_size.n, W = L.words;
            uint64_t* acc = (uint64_t*)SMILES_MALLOC(((size_t)W + 1) * sizeof(uint64_t));
            ok = (acc != NULL);
            for (int u = 0; ok && u < S.num_urfs; u++) {
                memset(acc, 0, (size_t)W * sizeof(uint64_t));
                int size = 0;
                double rc = 0.0;
                for (int f = 0; f < S.nfam; f++) {
                    if (S.fam[f].urf != u) continue;
                    const uint64_t* uni = S.uni + (size_t)f * (size_t)W;
                    for (int w = 0; w < W; w++) acc[w] |= uni[w];
                    size = S.fam[f].weight;
                    rc += S.fam[f].rc;
                    smiles__ring_mark_min(&B, &L, uni, size);
                    ok = smiles__ring_emit_family(&B, s, base + u, L.gv[S.fam[f].r], L.gv[S.fam[f].p],
                                                  L.gv[S.fam[f].q], S.fam[f].x >= 0 ? L.gv[S.fam[f].x] : -1, size);
                    if (!ok) break;
                }
                ok = ok && smiles__ring_emit_urf(&B, graph, &L, acc, size, rc);
            }
            for (int j = 0; ok && j < S.nsssr; j++) {
                int f = S.sssr[j];
                ok = smiles__ring_emit_sssr(&B, &L, S.proto + (size_t)f * (size_t)W, S.fam[f].weight);
            }
            SMILES_FREE(acc);
            smiles__ring_solution_free(&S);
        }
        smiles__ring_local_free(&L);
    }
    if (ok) ok = smiles__ring_pack(graph, &B, sys.num_systems, rank);
out:
    smiles__ring_build_free(&B);
    smiles__ring_systems_free(&sys);
    SMILES_FREE(rank);
    SMILES_FREE(loc);
    SMILES_FREE(sys_nu);
    if (!ok) smiles__ring_clear(graph);
    return ok;
}
```

> **Nota:** `smiles__ring_pack` usa `B->scratch`, por isso roda **antes** de `smiles__ring_build_free` (como acima).

Atualizar o Doxygen da declaração pública:

```c
/* Ring Perception: SSSR, Relevant Cycles, Unique Ring Families */
/**
 * @brief Perceive rings: a minimum cycle basis (SSSR) in ring_count/ring_sizes/
 *        ring_atoms (each ring an ordered cycle) and Unique Ring Families plus
 *        smallest-ring membership in ring_info
 * @note SSSR choice is deterministic and independent of atom order except among
 *       atoms Weisfeiler-Lehman refinement cannot separate; use URFs (not the
 *       SSSR) for order-invariant features. Rejects non-simple graphs.
 * @param graph Parsed molecular graph (modified in place; idempotent)
 * @return true on success (ring_info NULL for acyclic graphs); false for NULL,
 *         an empty graph, a non-simple graph or allocation failure (then no
 *         ring data is kept)
 * @complexity O(V + E) acyclic; per ring system with nu >= 2, O(n(n + m)) plus
 *             O(F nu m / 64), F = cycle families (F <= 2m^2 + nu n)
 * @reference Vismara (1997) doi:10.37236/1294; Kolodzik et al. (2012)
 *            doi:10.1021/ci200629w; Flachsenberg et al. (2017) doi:10.1021/acs.jcim.6b00736
 */
bool smiles_detect_rings(SmilesGraph* graph);
```

Remover o código antigo (DFS, `SmilesRingPool`, `SmilesRingCollector`, `smiles_dfs_find_cycles`, `MAX_RINGS`, `MAX_RING_SIZE`).

- [ ] **Step 4: Ver passar**

Run: `make test-rings test-sssr-fused; echo "exit=$?"`
Expected: `all ring API tests passed`, `ALL TESTS PASSED` do `test_sssr_fused`, `exit=0`.

- [ ] **Step 5: Suíte completa, clang local, memcheck**

Run:

```bash
make clean >/dev/null; make test EXTRA_CFLAGS=-Werror > /tmp/t6.out 2>&1; echo "test=$?"
make memcheck > /tmp/m6.out 2>&1; echo "memcheck=$?"
V=/tmp/claude-1000/-home-caio-Desktop-libsml/4960b57b-8865-4f8c-a5eb-aadcfc00daf6/scratchpad/zigvenv
for f in tests/unit/test_rings.c tests/unit/test_ring_internal.c; do $V/bin/python -m ziglang cc -std=c99 -Wall -Wextra -pedantic -O2 -UNDEBUG -Werror -Iinclude -D_POSIX_C_SOURCE=200809L -fsyntax-only $f 2>&1 | grep -E "warning|error" | grep -v "unused during compilation\|failed to rename"; done; echo clang-done
```

Expected: `test=0`, `memcheck=0`, nenhuma linha antes de `clang-done`. (Se o venv do zig não existir mais, recrie: `python3 -m venv $V && $V/bin/pip install ziglang`.)

- [ ] **Step 6: Commit**

```bash
git add include/smiles.h tests/unit/test_rings.c Makefile
git commit -m "feat(rings): replace DFS fundamental cycles with SSSR, relevant cycles and URFs"
```

---

### Task 7: Enumeração de ciclos relevantes e regressão da RingDecomposerLib

**Files:**
- Modify: `include/smiles.h` (implementar `smiles_urf_enumerate_cycles` após `smiles_detect_rings`)
- Create: `tests/data/rdl/molecule_00_0.dimacs` … `molecule_25_0.dimacs` (26 arquivos), `tests/data/rdl/LICENSE`, `tests/data/rdl/README.md`
- Create: `tests/unit/test_rings_rdl.c`; Modify: `tests/unit/test_rings.c`, `Makefile`

**Interfaces:**
- Consumes: `rcf_desc`, `sys_edge_ptr/sys_edges`, `atom_rank` (Task 6), `smiles__ring_local_build`, `smiles__ring_bfs_root`, `smiles__ring_cycle_order` (Task 5).
- Produces: `smiles_urf_enumerate_cycles` (contrato da Task 2: −1 limite/parada, −2 entrada inválida ou OOM).

- [ ] **Step 1: Trazer os grafos de regressão (fixados por commit)**

```bash
mkdir -p tests/data/rdl
git clone -q https://github.com/rareylab/RingDecomposerLib.git /tmp/rdl_src
git -C /tmp/rdl_src checkout -q 3a7ff93de0d9c4f6a5661508549c6063573f39c7
cp /tmp/rdl_src/test/molecule_*.dimacs tests/data/rdl/
cp /tmp/rdl_src/LICENSE tests/data/rdl/LICENSE
ls tests/data/rdl/*.dimacs | wc -l
```

Expected: `26`. `tests/data/rdl/README.md`:

```markdown
# RingDecomposerLib regression graphs

The `molecule_*.dimacs` files are copied unchanged from RingDecomposerLib
(https://github.com/rareylab/RingDecomposerLib, commit
3a7ff93de0d9c4f6a5661508549c6063573f39c7, `test/`), BSD-3-Clause, see
`LICENSE` in this directory. Each file lists a graph (`p edge V E R`, `e u v`)
and its relevant cycles as computed by NAOMI (`r ring_id ring_size u v`, one
line per ring edge). Used by `tests/unit/test_rings_rdl.c`.
```

- [ ] **Step 2: Testes que falham**

`tests/unit/test_rings_rdl.c`:

```c
/* Relevant cycles vs NAOMI ground truth on RingDecomposerLib's regression graphs. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

typedef struct { int* keys; int n, cap; } KeyList;   /* each cycle = sorted edge keys */

static void key_add(KeyList* k, int v) {
    if (k->n == k->cap) { k->cap = k->cap ? 2 * k->cap : 64; k->keys = realloc(k->keys, (size_t)k->cap * sizeof(int)); }
    k->keys[k->n++] = v;
}

/* Cycles are stored as "size, key_1..key_size" with keys = u * V + v (u < v), sorted. */
typedef struct { KeyList list; int V; const SmilesGraph* g; } Collect;

static bool collect_cb(const int* atoms, int size, void* ctx) {
    Collect* c = (Collect*)ctx;
    int keys[4096];
    for (int i = 0; i < size; i++) {
        int a = atoms[i], b = atoms[(i + 1) % size];
        keys[i] = a < b ? a * c->V + b : b * c->V + a;
    }
    qsort(keys, (size_t)size, sizeof(int), rt_cmp_int);
    key_add(&c->list, size);
    for (int i = 0; i < size; i++) key_add(&c->list, keys[i]);
    return true;
}

/* Split a flat list into cycles and sort the cycles for set comparison. */
static int cmp_cycle(const void* a, const void* b) {
    const int* x = *(const int* const*)a;
    const int* y = *(const int* const*)b;
    if (x[0] != y[0]) return x[0] < y[0] ? -1 : 1;
    for (int i = 1; i <= x[0]; i++) if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
    return 0;
}

static int split(const KeyList* k, int*** out) {
    int cnt = 0;
    for (int i = 0; i < k->n; i += k->keys[i] + 1) cnt++;
    *out = (int**)malloc((size_t)(cnt + 1) * sizeof(int*));
    int c = 0;
    for (int i = 0; i < k->n; i += k->keys[i] + 1) (*out)[c++] = k->keys + i;
    qsort(*out, (size_t)cnt, sizeof(int*), cmp_cycle);
    return cnt;
}

static void run_file(const char* path) {
    FILE* f = fopen(path, "r");
    RT_CHECK(f != NULL, "open %s", path);
    if (!f) return;
    char line[256];
    int V = 0, E = 0, R = 0, ne = 0;
    int* eu = NULL; int* ev = NULL;
    KeyList truth = {0}; int cur_id = -1, cur_size = 0, cur_start = 0;
    while (fgets(line, sizeof line, f)) {
        int a, b, id, sz;
        if (sscanf(line, "p edge %d %d %d", &V, &E, &R) == 3) {
            eu = (int*)malloc((size_t)(E + 1) * sizeof(int));
            ev = (int*)malloc((size_t)(E + 1) * sizeof(int));
        } else if (sscanf(line, "e %d %d", &a, &b) == 2) {
            eu[ne] = a - 1; ev[ne] = b - 1; ne++;
        } else if (sscanf(line, "r %d %d %d %d", &id, &sz, &a, &b) == 4) {
            if (id != cur_id) {
                if (cur_id != -1) qsort(truth.keys + cur_start + 1, (size_t)cur_size, sizeof(int), rt_cmp_int);
                cur_id = id; cur_size = sz; cur_start = truth.n;
                key_add(&truth, sz);
            }
            a--; b--;
            key_add(&truth, a < b ? a * V + b : b * V + a);
        }
    }
    if (cur_id != -1) qsort(truth.keys + cur_start + 1, (size_t)cur_size, sizeof(int), rt_cmp_int);
    fclose(f);
    SmilesGraph* g = rt_graph_from_edges(V, ne, eu, ev);
    bool ok = smiles_detect_rings(g);
    RT_CHECK(ok, "%s: detect_rings", path);
    Collect c = { {0}, V, g };
    double total = 0;
    for (int u = 0; ok && u < smiles_urf_count(g); u++) {
        int got = smiles_urf_enumerate_cycles(g, u, 1000000, collect_cb, &c);
        RT_CHECK(got >= 0 && (double)got == smiles_urf_cycle_count(g, u),
                 "%s: URF %d enumerated %d of %.0f", path, u, got, smiles_urf_cycle_count(g, u));
        total += smiles_urf_cycle_count(g, u);
    }
    RT_CHECK((int)total == R, "%s: %d relevant cycles (NAOMI %d)", path, (int)total, R);
    int** A; int** B;
    int na = split(&c.list, &A), nb = split(&truth, &B);
    bool same = (na == nb);
    for (int i = 0; same && i < na; i++) same = cmp_cycle(&A[i], &B[i]) == 0;
    RT_CHECK(same, "%s: relevant cycle sets equal NAOMI", path);
    printf("  [%s] %s: V=%d E=%d relevant cycles=%d\n", same ? "OK" : "FAIL", path, V, ne, R);
    free(A); free(B); free(c.list.keys); free(truth.keys); free(eu); free(ev);
    smiles_graph_free(g);
}

int main(void) {
    printf("=== RingDecomposerLib regression graphs ===\n");
    char path[64];
    for (int i = 0; i < 26; i++) {
        snprintf(path, sizeof path, "tests/data/rdl/molecule_%02d_0.dimacs", i);
        run_file(path);
    }
    return rt_failures == 0 ? 0 : 1;
}
```

Acrescentar a `test_rings.c` (e chamar na `main`):

```c
typedef struct { const SmilesGraph* g; int count; int size; bool ordered; } EnumCheck;

static bool enum_cb(const int* atoms, int size, void* ctx) {
    EnumCheck* c = (EnumCheck*)ctx;
    c->count++;
    if (size != c->size || !rt_is_ordered_cycle(c->g, atoms, size)) c->ordered = false;
    return true;
}

static void test_enumeration(void) {
    SmilesGraph* g = rings_of("C1Cc2ccc(cc2)CCc2ccc1cc2");
    int big = -1;
    for (int u = 0; u < smiles_urf_count(g); u++) if (smiles_urf_size(g, u) == 12) big = u;
    RT_CHECK(big >= 0 && smiles_urf_cycle_count(g, big) == 4.0, "paracyclophane 12-ring URF has 4 cycles");
    EnumCheck c = { g, 0, 12, true };
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 100, enum_cb, &c) == 4 && c.count == 4 && c.ordered,
             "enumerates 4 ordered 12-cycles");
    c.count = 0;
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 4, enum_cb, &c) == 4, "cap equal to count is not truncation");
    c.count = 0;
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 2, enum_cb, &c) == -1 && c.count == 2, "cap 2 truncates");
    RT_CHECK(smiles_urf_enumerate_cycles(g, 99, 10, enum_cb, &c) == -2, "invalid URF");
    RT_CHECK(smiles_urf_enumerate_cycles(NULL, 0, 10, enum_cb, &c) == -2, "NULL graph");
    smiles_graph_free(g);
    g = rings_of("C1CCCCC1");
    c.count = 0; c.size = 6; c.g = g; c.ordered = true;
    RT_CHECK(smiles_urf_enumerate_cycles(g, 0, 10, enum_cb, &c) == 1 && c.ordered, "single ring enumerates itself");
    smiles_graph_free(g);
}
```

Makefile: `test-rings-rdl` em `test:` e `test_rings_rdl` em `MEMCHECK_TESTS`.

- [ ] **Step 3: Ver falhar**

Run: `make test-rings-rdl; echo "exit=$?"`
Expected: falha de link (`undefined reference to smiles_urf_enumerate_cycles`), `exit=2`.

- [ ] **Step 4: Implementar**

```c
/* Up to `cap` shortest paths r -> v in the restricted DAG, each stored as
 * len = dist[v] + 1 local vertices starting at r. Returns the number stored
 * (never more than cap). */
static int smiles__ring_dag_paths(const SmilesRingLocal* L, int r, int v, const int* dist,
                                  const unsigned char* reach, int cap, int* out,
                                  int* stack_v, int* stack_k, int* cur) {
    int len = dist[v] + 1, count = 0, sp = 0;
    stack_v[sp] = v; stack_k[sp] = L->row[v]; cur[len - 1] = v; sp++;
    while (sp > 0 && count < cap) {
        int y = stack_v[sp - 1];
        if (y == r) {
            memcpy(out + (size_t)count * (size_t)len, cur, (size_t)len * sizeof(int));
            count++;
            sp--;
            continue;
        }
        int k = stack_k[sp - 1], found = -1;
        while (k < L->row[y + 1]) {
            int z = L->col[k++];
            if ((z == r || reach[z]) && dist[z] + 1 == dist[y]) { found = z; break; }
        }
        stack_k[sp - 1] = k;
        if (found < 0) { sp--; continue; }
        stack_v[sp] = found; stack_k[sp] = L->row[found]; cur[len - 1 - sp] = found; sp++;
    }
    return count;
}

int smiles_urf_enumerate_cycles(const SmilesGraph* graph, int urf, int max_cycles,
                                SmilesCycleCallback callback, void* ctx) {
    const SmilesRingInfo* ri = smiles__ring_info_for_urf(graph, urf);
    if (!ri || max_cycles < 0 || !callback) return -2;
    int n = graph->num_atoms, delivered = 0, result = 0;
    int* loc = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    int* atoms = (int*)SMILES_MALLOC(((size_t)n + 1) * sizeof(int));
    if (!loc || !atoms) { SMILES_FREE(loc); SMILES_FREE(atoms); return -2; }
    for (int i = 0; i < n; i++) loc[i] = -1;
    for (int f = 0; f < ri->num_rcfs && result == 0; f++) {
        if (ri->rcf_urf[f] != urf) continue;
        const int* d = ri->rcf_desc + 6 * f;   /* sys, r, p, q, x, length */
        int sys = d[0], w = d[5];
        SmilesRingLocal L;
        if (!smiles__ring_local_build(graph, ri->sys_edges + ri->sys_edge_ptr[sys],
                                      ri->sys_edge_ptr[sys + 1] - ri->sys_edge_ptr[sys],
                                      ri->atom_rank, loc, &L)) { result = -2; break; }
        if (d[4] == -2) {   /* single-cycle system */
            uint64_t* all = (uint64_t*)SMILES_CALLOC((size_t)L.words + 1, sizeof(uint64_t));
            int* order = (int*)SMILES_MALLOC(3 * ((size_t)L.n + 1) * sizeof(int));
            if (!all || !order) { result = -2; }
            else if (delivered == max_cycles) { result = -1; }
            else {
                for (int e = 0; e < L.m; e++) smiles__ring_set_bit(all, e);
                smiles__ring_cycle_order(&L, all, order, order + L.n, order + 2 * L.n);
                for (int i = 0; i < w; i++) atoms[i] = L.gv[order[i]];
                delivered++;
                if (!callback(atoms, w, ctx)) result = -1;
            }
            SMILES_FREE(all); SMILES_FREE(order);
            smiles__ring_local_free(&L);
            continue;
        }
        int r = -1, p = -1, q = -1, x = -1;
        for (int i = 0; i < L.n; i++) {
            if (L.gv[i] == d[1]) r = i;
            if (L.gv[i] == d[2]) p = i;
            if (L.gv[i] == d[3]) q = i;
            if (d[4] >= 0 && L.gv[i] == d[4]) x = i;
        }
        size_t ln = (size_t)L.n;
        int* dist = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        int* pred = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        unsigned char* reach = (unsigned char*)SMILES_MALLOC(ln + 1);
        double* np = (double*)SMILES_MALLOC((ln + 1) * sizeof(double));
        int* queue = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        unsigned char* color = (unsigned char*)SMILES_MALLOC(ln + 1);
        int* sv = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        int* sk = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        int* cur = (int*)SMILES_MALLOC((ln + 1) * sizeof(int));
        int* mark = (int*)SMILES_CALLOC(ln + 1, sizeof(int));
        int* pp = NULL; int* pq = NULL;
        if (!dist || !pred || !reach || !np || !queue || !color || !sv || !sk || !cur || !mark) result = -2;
        if (result == 0) {
            smiles__ring_bfs_root(&L, r, dist, pred, reach, np, queue, color);
            int remaining = max_cycles - delivered;
            double cp = np[p] < (double)remaining + 1.0 ? np[p] : (double)remaining + 1.0;
            double cq = np[q] < (double)remaining + 1.0 ? np[q] : (double)remaining + 1.0;
            int capp = (int)cp, capq = (int)cq;
            int lp = dist[p] + 1, lq = dist[q] + 1;
            pp = (int*)SMILES_MALLOC(((size_t)capp * (size_t)lp + 1) * sizeof(int));
            pq = (int*)SMILES_MALLOC(((size_t)capq * (size_t)lq + 1) * sizeof(int));
            if (!pp || !pq) result = -2;
            if (result == 0) {
                int npp = smiles__ring_dag_paths(&L, r, p, dist, reach, capp, pp, sv, sk, cur);
                int npq = smiles__ring_dag_paths(&L, r, q, dist, reach, capq, pq, sv, sk, cur);
                int stamp = 0;
                for (int a = 0; a < npp && result == 0; a++) {
                    for (int b = 0; b < npq && result == 0; b++) {
                        const int* A = pp + (size_t)a * (size_t)lp;
                        const int* Bq = pq + (size_t)b * (size_t)lq;
                        stamp++;
                        bool simple = true;
                        for (int i = 1; i < lp; i++) mark[A[i]] = stamp;
                        for (int i = 1; i < lq && simple; i++) if (mark[Bq[i]] == stamp) simple = false;
                        if (x >= 0 && mark[x] == stamp) simple = false;
                        if (!simple) continue;
                        if (delivered == max_cycles) { result = -1; break; }
                        int k = 0;
                        for (int i = 0; i < lp; i++) atoms[k++] = L.gv[A[i]];
                        if (x >= 0) atoms[k++] = L.gv[x];
                        for (int i = lq - 1; i >= 1; i--) atoms[k++] = L.gv[Bq[i]];
                        delivered++;
                        if (!callback(atoms, k, ctx)) result = -1;
                    }
                }
            }
        }
        SMILES_FREE(dist); SMILES_FREE(pred); SMILES_FREE(reach); SMILES_FREE(np);
        SMILES_FREE(queue); SMILES_FREE(color); SMILES_FREE(sv); SMILES_FREE(sk);
        SMILES_FREE(cur); SMILES_FREE(mark); SMILES_FREE(pp); SMILES_FREE(pq);
        smiles__ring_local_free(&L);
    }
    SMILES_FREE(loc);
    SMILES_FREE(atoms);
    return result == 0 ? delivered : result;
}
```

- [ ] **Step 5: Ver passar (26 grafos + enumeração)**

Run: `make test-rings test-rings-rdl; echo "exit=$?"`
Expected: 26 linhas `[OK] tests/data/rdl/molecule_XX_0.dimacs`, `all ring API tests passed`, `exit=0`. Uma divergência aqui é bug no solver (Tasks 5–6): systematic-debugging, comparando com a lógica de `RDL_findpaths`/`RDL_vismara` da RingDecomposerLib no commit fixado.

- [ ] **Step 6: Memcheck e commit**

Run: `make memcheck MEMCHECK_TESTS="test_rings test_rings_rdl"; echo "exit=$?"`
Expected: `exit=0`.

```bash
git add include/smiles.h tests/unit/test_rings.c tests/unit/test_rings_rdl.c tests/data/rdl Makefile
git commit -m "feat(rings): enumerate relevant cycles per URF; add RingDecomposerLib regression graphs"
```

---

### Task 8: Invariância por permutação e injeção de falha de alocação

**Files:**
- Create: `tests/unit/test_rings_invariance.c`, `tests/unit/test_rings_alloc.c`
- Modify: `Makefile`

**Interfaces:**
- Consumes: API pública (Tasks 2, 6, 7), helpers `rt_permute`, `rt_shuffle`, tabela.
- Produces: suítes `test_rings_invariance` (amostra `benchmarks/datasets/chembl/chembl_small_10k.csv`, 3 permutações por molécula em `make test`; 20 com `RING_INVARIANCE_PERMS=20`) e `test_rings_alloc`.

- [ ] **Step 1: Testes (devem passar de primeira se Tasks 5–7 estiverem corretas; um teste que passa de primeira aqui é aceitável porque verifica propriedades globais, não comportamento novo — registre no ledger)**

`tests/unit/test_rings_invariance.c`:

```c
/* Atom-permutation invariance of URFs, relevant-cycle counts, smallest rings
 * and SSSR sizes; SSSR atom sets must match when WL separates every atom. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static int cmp_str(const void* a, const void* b) {
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

/* Canonical text of the ring data of g with atoms renamed by map (map[i] =
 * name of atom i). Sets are sorted, so equal text == equal sets. */
static char* ring_signature(const SmilesGraph* g, const int* map, bool with_sssr_atoms) {
    size_t cap = 1 << 16, len = 0;
    char* out = (char*)malloc(cap);
    int n = g->num_atoms, U = smiles_urf_count(g);
    char** items = (char**)malloc(((size_t)U + 1) * sizeof(char*));
    for (int u = 0; u < U; u++) {
        const int* a; const int* b;
        int na = smiles_urf_atoms(g, u, &a), nb = smiles_urf_bonds(g, u, &b);
        int* aa = (int*)malloc(((size_t)na + 1) * sizeof(int));
        int* bb = (int*)malloc(((size_t)nb + 1) * sizeof(int));
        for (int i = 0; i < na; i++) aa[i] = map[a[i]];
        for (int i = 0; i < nb; i++) {
            int s = b[i], u0 = smiles__ring_slot_src(g, s), v0 = g->col_indices[s];
            int x = map[u0], y = map[v0];
            bb[i] = x < y ? x * n + y : y * n + x;
        }
        qsort(aa, (size_t)na, sizeof(int), rt_cmp_int);
        qsort(bb, (size_t)nb, sizeof(int), rt_cmp_int);
        size_t ic = 64 + 12 * ((size_t)na + (size_t)nb);
        items[u] = (char*)malloc(ic);
        int w = snprintf(items[u], ic, "%d:%.0f:", smiles_urf_size(g, u), smiles_urf_cycle_count(g, u));
        for (int i = 0; i < na; i++) w += snprintf(items[u] + w, ic - (size_t)w, "%d,", aa[i]);
        w += snprintf(items[u] + w, ic - (size_t)w, "|");
        for (int i = 0; i < nb; i++) w += snprintf(items[u] + w, ic - (size_t)w, "%d,", bb[i]);
        free(aa); free(bb);
    }
    qsort(items, (size_t)U, sizeof(char*), cmp_str);
    for (int u = 0; u < U; u++) {
        size_t l = strlen(items[u]);
        while (len + l + 2 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        memcpy(out + len, items[u], l); len += l; out[len++] = ';';
        free(items[u]);
    }
    free(items);
    int* mr = (int*)malloc(((size_t)n + 1) * sizeof(int));
    for (int i = 0; i < n; i++) mr[map[i]] = smiles_atom_smallest_ring(g, i);
    for (int i = 0; i < n; i++) {
        while (len + 16 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        len += (size_t)snprintf(out + len, cap - len, "%d,", mr[i]);
    }
    free(mr);
    int* sizes = (int*)malloc(((size_t)g->ring_count + 1) * sizeof(int));
    for (int r = 0; r < g->ring_count; r++) sizes[r] = g->ring_sizes[r];
    qsort(sizes, (size_t)g->ring_count, sizeof(int), rt_cmp_int);
    for (int r = 0; r < g->ring_count; r++) {
        while (len + 16 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        len += (size_t)snprintf(out + len, cap - len, "s%d,", sizes[r]);
    }
    free(sizes);
    if (with_sssr_atoms) {
        char** rings = (char**)malloc(((size_t)g->ring_count + 1) * sizeof(char*));
        for (int r = 0; r < g->ring_count; r++) {
            int sz = g->ring_sizes[r];
            int* aa = (int*)malloc((size_t)sz * sizeof(int));
            for (int i = 0; i < sz; i++) aa[i] = map[g->ring_atoms[r][i]];
            qsort(aa, (size_t)sz, sizeof(int), rt_cmp_int);
            rings[r] = (char*)malloc(12 * (size_t)sz + 4);
            int w = 0;
            for (int i = 0; i < sz; i++) w += snprintf(rings[r] + w, 12 * (size_t)sz + 4 - (size_t)w, "%d.", aa[i]);
            free(aa);
        }
        qsort(rings, (size_t)g->ring_count, sizeof(char*), cmp_str);
        for (int r = 0; r < g->ring_count; r++) {
            size_t l = strlen(rings[r]);
            while (len + l + 2 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
            memcpy(out + len, rings[r], l); len += l; out[len++] = '/';
            free(rings[r]);
        }
        free(rings);
    }
    out[len] = '\0';
    return out;
}
```

```c
static bool wl_discrete(const SmilesGraph* g) {
    int n = g->num_atoms;
    int* r = (int*)malloc(((size_t)n + 1) * sizeof(int));
    bool ok = smiles__ring_wl_ranks(g, r);
    int maxr = -1;
    for (int i = 0; i < n; i++) if (r[i] > maxr) maxr = r[i];
    free(r);
    return ok && maxr == n - 1;
}

static int checked = 0;

static void check_molecule(const char* smi, int perms, unsigned* seed) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
    if (!g || g->ring_count == 0) { smiles_graph_free(g); return; }
    int n = g->num_atoms;
    int* id = (int*)malloc((size_t)n * sizeof(int));
    int* perm = (int*)malloc((size_t)n * sizeof(int));
    int* inv = (int*)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) id[i] = i;
    bool discrete = wl_discrete(g);
    char* ref = ring_signature(g, id, discrete);
    for (int t = 0; t < perms; t++) {
        for (int i = 0; i < n; i++) perm[i] = i;
        rt_shuffle(perm, n, seed);
        SmilesGraph* h = rt_permute(g, perm);
        RT_CHECK(smiles_detect_rings(h), "%s: detect on permutation", smi);
        for (int i = 0; i < n; i++) inv[perm[i]] = i;   /* h atom j corresponds to g atom inv[j] */
        char* sig = ring_signature(h, inv, discrete);
        RT_CHECK(strcmp(ref, sig) == 0, "%s: ring data changes under permutation %d", smi, t);
        free(sig);
        smiles_graph_free(h);
    }
    checked++;
    free(ref); free(id); free(perm); free(inv);
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Ring perception: permutation invariance ===\n");
    const char* env = getenv("RING_INVARIANCE_PERMS");
    int perms = env ? atoi(env) : 3;
    unsigned seed = 20261011u;
    for (int c = 0; c < RT_TABLE_LEN; c++) check_molecule(RT_TABLE[c].smiles, 20, &seed);
    FILE* f = fopen("benchmarks/datasets/chembl/chembl_small_10k.csv", "r");
    RT_CHECK(f != NULL, "open ChEMBL sample");
    if (f) {
        char line[1 << 14];
        if (!fgets(line, sizeof line, f)) line[0] = '\0';   /* header */
        while (fgets(line, sizeof line, f)) {
            char* s = strchr(line, ',');
            if (!s) continue;
            s++;
            char* e = strchr(s, ',');
            if (e) *e = '\0';
            check_molecule(s, perms, &seed);
        }
        fclose(f);
    }
    printf("  molecules with rings checked: %d (%d permutations each)\n", checked, perms);
    printf(rt_failures ? "  %d failure(s)\n" : "  invariance holds\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
```

`tests/unit/test_rings_alloc.c`:

```c
/* Allocation-failure injection: fail the k-th allocation inside
 * smiles_detect_rings for every k; it must return false, leave no ring data
 * and leak nothing (LeakSanitizer / Valgrind check the latter). */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

static long alloc_count = 0, fail_at = -1;
static bool counting = false;

static bool inject(void) {
    if (!counting) return false;
    return ++alloc_count == fail_at;
}
static void* t_malloc(size_t s) { return inject() ? NULL : malloc(s); }
static void* t_calloc(size_t n, size_t s) { return inject() ? NULL : calloc(n, s); }
static void* t_realloc(void* p, size_t s) { return inject() ? NULL : realloc(p, s); }

#define SMILES_MALLOC(sz)      t_malloc(sz)
#define SMILES_CALLOC(n, sz)   t_calloc((n), (sz))
#define SMILES_REALLOC(p, sz)  t_realloc((p), (sz))
#define SMILES_FREE(p)         free(p)
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

static int failures = 0;

static void run(const char* smi) {
    int tried = 0;
    for (fail_at = 1;; fail_at++) {
        SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
        alloc_count = 0;
        counting = true;
        bool ok = smiles_detect_rings(g);
        counting = false;
        if (ok && alloc_count < fail_at) { smiles_graph_free(g); break; }   /* no failure hit */
        tried++;
        if (ok || g->ring_count != 0 || g->ring_info != NULL || g->ring_atoms != NULL) {
            failures++;
            printf("  [FAIL] %s: allocation %ld failed but state not clean\n", smi, fail_at);
        }
        smiles_graph_free(g);
    }
    printf("  [OK] %s: %d failure points exercised\n", smi, tried);
}

int main(void) {
    printf("=== Ring perception: allocation failures ===\n");
    run("c1ccc2ccccc2c1");
    run("C1C2CC3CC1CC(C2)C3");
    run("C1Cc2ccc(cc2)CCc2ccc1cc2");
    run("C1CCC2(C1)CCCCC2.CCO");
    return failures == 0 ? 0 : 1;
}
```

> **Nota:** se `smiles_detect_rings` for bem-sucedida em uma rodada em que a falha injetada ocorreu (ex.: alocação opcional), o laço a trata como falha de estado — isso é desejado: toda falha de alocação deve resultar em `false`.

Makefile: `test-rings-invariance` e `test-rings-alloc` em `test:`; `test_rings_invariance test_rings_alloc` em `MEMCHECK_TESTS`.

- [ ] **Step 2: Rodar**

Run: `make test-rings-invariance test-rings-alloc; echo "exit=$?"`
Expected: `invariance holds` com `molecules with rings checked:` próximo de 9.900, cada caso de alocação `[OK]`, `exit=0`. Qualquer falha é bug real: systematic-debugging (a mensagem nomeia o SMILES).

- [ ] **Step 3: Rodada completa de 20 permutações (aceite da spec 8.2) e memcheck**

Run: `RING_INVARIANCE_PERMS=20 ./build/tests/test_rings_invariance | tail -3; make memcheck MEMCHECK_TESTS="test_rings_alloc test_rings_invariance"; echo "exit=$?"`
Expected: `invariance holds` e `exit=0`.

- [ ] **Step 4: Commit**

```bash
git add tests/unit/test_rings_invariance.c tests/unit/test_rings_alloc.c Makefile
git commit -m "test(rings): permutation invariance on ChEMBL sample and allocation-failure injection"
```

---

### Task 9: Aromaticidade sobre ciclos relevantes

**Files:**
- Modify: `include/smiles.h` (`smiles_detect_aromaticity`, constantes, Doxygen)
- Create: `tests/unit/test_rings_aromatic.c`, `tests/unit/test_rings_aromatic_cap.c`
- Modify: `Makefile`

**Interfaces:**
- Consumes: `smiles_urf_enumerate_cycles`, `is_ring_aromatic` (existente).
- Produces: `SMILES_AROMATIC_MAX_RING` (8; o `is_ring_aromatic` existente rejeita anéis > 8, então candidatos maiores seriam descartados de qualquer forma — equivalente ao limite 24 da spec, ver ruling), `SMILES_AROMATIC_CYCLE_CAP` (1000, sobrescrevível com `#define` antes da implementação), flag `aromaticity_approximate`.

- [ ] **Step 1: Testes que falham**

`tests/unit/test_rings_aromatic.c`:

```c
/* Aromaticity evaluated on relevant cycles (URFs) instead of the old DFS rings. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static void test_partial_kekule_naphthalene(void) {
    /* Second ring written in Kekule form; the old fundamental basis merged it
     * into a 10-ring (> 8, never aromatic), so atoms 4..7 were not marked. */
    SmilesGraph* g = smiles_parse_ex("c1ccc2C=CC=Cc2c1", SMILES_PARSE_FULL_VALIDATION);
    RT_CHECK(g != NULL, "parses");
    for (int i = 4; i <= 7; i++)
        RT_CHECK(g && g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE, "atom %d aromatic", i);
    RT_CHECK(!smiles_aromaticity_is_approximate(g), "exact");
    smiles_graph_free(g);
}

static void test_existing_behaviour(void) {
    const char* aromatic[] = { "c1ccccc1", "c1ccncc1", "c1cc[nH]c1", "c1ccoc1", "c1ccc2[nH]ccc2c1" };
    for (int k = 0; k < 5; k++) {
        SmilesGraph* g = smiles_parse_ex(aromatic[k], SMILES_PARSE_FULL_VALIDATION);
        RT_CHECK(g != NULL, "%s parses", aromatic[k]);
        for (int i = 0; g && i < g->num_atoms; i++)
            RT_CHECK(g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE, "%s atom %d aromatic", aromatic[k], i);
        smiles_graph_free(g);
    }
    SmilesGraph* g = smiles_parse_ex("C1CCCCC1", SMILES_PARSE_FULL_VALIDATION);
    for (int i = 0; i < 6; i++) RT_CHECK(g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE, "cyclohexane not aromatic");
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Aromaticity on relevant cycles ===\n");
    test_partial_kekule_naphthalene();
    test_existing_behaviour();
    printf(rt_failures ? "  %d failure(s)\n" : "  aromaticity tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
```

`tests/unit/test_rings_aromatic_cap.c`:

```c
/* With the cycle cap lowered to 2, a size-8 URF with 4 relevant cycles makes
 * aromaticity approximate (and says so). */
#include <stdio.h>
#define SMILES_AROMATIC_CYCLE_CAP 2
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

int main(void) {
    SmilesGraph* g = smiles_parse_ex("C12CC(C2)CC3CC(C3)C1", SMILES_PARSE_FULL_VALIDATION);
    int ok = g && smiles_aromaticity_is_approximate(g);
    printf(ok ? "  [OK] approximate flag set\n" : "  [FAIL] approximate flag not set\n");
    SmilesGraph* h = smiles_parse_ex("c1ccccc1", SMILES_PARSE_FULL_VALIDATION);
    int ok2 = h && !smiles_aromaticity_is_approximate(h);
    printf(ok2 ? "  [OK] benzene exact\n" : "  [FAIL] benzene approximate\n");
    smiles_graph_free(g);
    smiles_graph_free(h);
    return (ok && ok2) ? 0 : 1;
}
```

Makefile: `test-rings-aromatic` e `test-rings-aromatic-cap` em `test:`; ambos em `MEMCHECK_TESTS`.

- [ ] **Step 2: Ver falhar**

Run: `make test-rings-aromatic test-rings-aromatic-cap; echo "exit=$?"`
Expected: `[FAIL] approximate flag not set` (a flag nunca é escrita) e, se a montagem nova já corrigiu os anéis, `test_partial_kekule_naphthalene` pode passar via SSSR — registre no ledger qual falhou; o teste de `cap` falha obrigatoriamente. `exit=2`.

- [ ] **Step 3: Implementar**

Antes de `count_pi_electrons_in_ring`:

```c
/* Candidate rings for Hückel: relevant cycles up to this size (is_ring_aromatic
 * rejects larger rings, so enumerating them would be wasted work). */
#define SMILES_AROMATIC_MAX_RING 8
#ifndef SMILES_AROMATIC_CYCLE_CAP
#define SMILES_AROMATIC_CYCLE_CAP 1000
#endif
```

Substituir o corpo de `smiles_detect_aromaticity` por:

```c
static bool smiles__aromatic_cycle_cb(const int* atoms, int size, void* ctx) {
    SmilesGraph* graph = (SmilesGraph*)ctx;
    if (is_ring_aromatic(graph, atoms, size)) {
        for (int i = 0; i < size; i++) graph->atoms[atoms[i]].is_aromatic = SMILES_AROMATIC_TRUE;
    }
    return true;
}

bool smiles_detect_aromaticity(SmilesGraph* graph) {
    if (!graph) return false;

    /* No rings: keep the parser-assigned aromaticity (lowercase atoms). */
    SmilesRingInfo* ri = graph->ring_info;
    if (!ri) return true;

    /* Preserve aromaticity written in the SMILES and only EXTEND it with
     * Hückel's rule, applied to every relevant cycle (not to one particular
     * SSSR, which is not unique). Never removes input aromaticity. */
    ri->aromaticity_approximate = false;
    for (int u = 0; u < ri->num_urfs; u++) {
        int size = ri->urf_size[u];
        if (size < 3 || size > SMILES_AROMATIC_MAX_RING) continue;
        int got = smiles_urf_enumerate_cycles(graph, u, SMILES_AROMATIC_CYCLE_CAP,
                                              smiles__aromatic_cycle_cb, graph);
        if (got == -2) return false;
        if (got == -1) ri->aromaticity_approximate = true;
    }
    return true;
}
```

Atualizar o Doxygen da declaração de `smiles_detect_aromaticity`: candidatos = ciclos relevantes de tamanho 3–8 de cada URF; limite `SMILES_AROMATIC_CYCLE_CAP` por URF, com `smiles_aromaticity_is_approximate`; política "nunca remove aromaticidade da entrada" (ciclobutadieno fora de escopo); `@complexity O(sum over URFs of size <= 8 of cycles * size)`.

- [ ] **Step 4: Ver passar, suíte completa e commit**

Run: `make test-rings-aromatic test-rings-aromatic-cap && make test > /tmp/t9.out 2>&1; echo "exit=$?"`
Expected: `aromaticity tests passed`, `[OK] approximate flag set`, `[OK] benzene exact`, `exit=0` (inclui `test_tpsa`, `test_logp`, `test_hybridization`, `test_aromaticity` não está em `make test` — rode-o à parte e confirme que só a falha conhecida do ciclobutadieno permanece: `make -s build/tests/test_aromaticity 2>/dev/null; gcc -std=c99 -Iinclude -o /tmp/ta tests/unit/test_aromaticity.c -lm && /tmp/ta | grep FAIL` → apenas `Cyclobutadiene`).

```bash
git add include/smiles.h tests/unit/test_rings_aromatic.c tests/unit/test_rings_aromatic_cap.c Makefile
git commit -m "feat(aromaticity): apply Hückel to relevant cycles of each URF"
```

---

### Task 10: Consumidores — binding Python e extrator de features do GNN

**Files:**
- Modify: `bindings/python/sml.py`, `gnn/training/extract_features.c`

**Interfaces:**
- Consumes: API pública das Tasks 2/6.
- Produces: `Molecule.ring_families()` → lista de `dict(size, atoms, bonds, cycle_count)`; `Molecule.smallest_ring(atom)`; no GNN, `atom_in_ring`/`smallest_ring_size` via `smiles_atom_smallest_ring`.

- [ ] **Step 1: Teste Python que falha**

```bash
gcc -std=c99 -O2 -fPIC -shared -Iinclude -o bindings/python/libsml.so bindings/python/libsml_shim.c -lm
cd bindings/python && python3 - <<'EOF'
import sml
m = sml.Molecule("c1ccc2ccccc2c1")
assert sorted(s for s, _ in m.rings) == [6, 6], m.rings
fams = m.ring_families()
assert sorted(f["size"] for f in fams) == [6, 6], fams
assert all(f["cycle_count"] == 1.0 for f in fams)
assert m.smallest_ring(3) == 6
p = sml.Molecule("C1Cc2ccc(cc2)CCc2ccc1cc2")
assert p.smallest_ring(0) == 12
print("python binding OK")
EOF
```

Expected: `AttributeError: 'Molecule' object has no attribute 'ring_families'`. (Leia `sml.py` para confirmar o nome do construtor/classe — ajuste a chamada do teste ao construtor real e registre no ledger.)

- [ ] **Step 2: Implementar no binding**

Após as assinaturas existentes (`_lib.smiles_free_string...`):

```python
_lib.smiles_urf_count.argtypes = [ctypes.POINTER(_SmilesGraph)]
_lib.smiles_urf_count.restype = ctypes.c_int
_lib.smiles_urf_size.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_urf_size.restype = ctypes.c_int
_lib.smiles_urf_atoms.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int,
                                  ctypes.POINTER(ctypes.POINTER(ctypes.c_int))]
_lib.smiles_urf_atoms.restype = ctypes.c_int
_lib.smiles_urf_bonds.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int,
                                  ctypes.POINTER(ctypes.POINTER(ctypes.c_int))]
_lib.smiles_urf_bonds.restype = ctypes.c_int
_lib.smiles_urf_cycle_count.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_urf_cycle_count.restype = ctypes.c_double
_lib.smiles_atom_smallest_ring.argtypes = [ctypes.POINTER(_SmilesGraph), ctypes.c_int]
_lib.smiles_atom_smallest_ring.restype = ctypes.c_int
```

Na classe da molécula, após a propriedade `ring_count`:

```python
    def ring_families(self):
        """Unique Ring Families: list of dicts with size, atoms, bonds
        (as (u, v) atom pairs) and cycle_count (relevant cycles)."""
        self._ensure_rings()
        g = self._ptr
        col = g.contents.col_indices
        rp = g.contents.row_ptr
        n = g.contents.num_atoms
        def slot_src(e):
            lo, hi = 0, n - 1
            while lo < hi:
                mid = (lo + hi + 1) // 2
                if rp[mid] <= e:
                    lo = mid
                else:
                    hi = mid - 1
            return lo
        result = []
        for u in range(_lib.smiles_urf_count(g)):
            ap = ctypes.POINTER(ctypes.c_int)()
            bp = ctypes.POINTER(ctypes.c_int)()
            na = _lib.smiles_urf_atoms(g, u, ctypes.byref(ap))
            nb = _lib.smiles_urf_bonds(g, u, ctypes.byref(bp))
            result.append({
                "size": _lib.smiles_urf_size(g, u),
                "atoms": [ap[i] for i in range(na)],
                "bonds": [(slot_src(bp[i]), col[bp[i]]) for i in range(nb)],
                "cycle_count": _lib.smiles_urf_cycle_count(g, u),
            })
        return result

    def smallest_ring(self, atom):
        """Size of the smallest ring through atom (0 if acyclic)."""
        self._ensure_rings()
        return _lib.smiles_atom_smallest_ring(self._ptr, atom)
```

- [ ] **Step 3: Ver passar**

Run: o mesmo bloco do Step 1.
Expected: `python binding OK`.

- [ ] **Step 4: GNN**

Em `gnn/training/extract_features.c`, substituir as funções `atom_in_ring` e `smallest_ring_size` por:

```c
/* Atom in any ring (exact, from relevant cycles; order-invariant) */
static int atom_in_ring(const SmilesGraph* g, int atom_idx) {
    return smiles_atom_smallest_ring(g, atom_idx) > 0;
}

/* Smallest ring containing this atom (0 if not in ring); exact and
 * atom-order invariant (smallest relevant cycle). */
static int smallest_ring_size(const SmilesGraph* g, int atom_idx) {
    int s = smiles_atom_smallest_ring(g, atom_idx);
    return s > 0 ? s : 0;
}
```

Run: `gcc -std=c99 -Wall -Wextra -pedantic -O2 -Iinclude -o /tmp/extract gnn/training/extract_features.c -lm 2>&1 | head; echo "build=$?"`
Expected: `build=0` sem warnings (se o arquivo tiver dependências adicionais de include, siga o comando de build documentado no topo do próprio arquivo e registre no ledger).

- [ ] **Step 5: Commit**

```bash
git add bindings/python/sml.py gnn/training/extract_features.c
git commit -m "feat(bindings): expose URFs and smallest rings in Python; use exact smallest ring in GNN features"
```

(`bindings/python/libsml.so` é artefato; não commitar.)

---

### Task 11: Oráculo no ChEMBL completo e regressão química (aceite)

**Files:**
- Create: `benchmarks/ring_oracle/dump_rings.c`, `benchmarks/ring_oracle/compare_rdl.py`, `benchmarks/ring_oracle/chem_regression.py`, `benchmarks/ring_oracle/README.md`
- Create (resultados): `benchmarks/results/ring_oracle_<AAAA-MM-DD>/{summary.txt,divergences.txt,chem_regression.txt}`

**Interfaces:**
- Consumes: API pública; RDKit 2025.09.3 do sistema (`python3`, não o `venv/`).
- Produces: relatório de aceite com **0 divergências**.

- [ ] **Step 1: `dump_rings.c`** — lê SMILES (um por linha) do stdin; para cada linha imprime `idx\tstatus\tnu\tnurf\tnrc\tsssr_sizes\turf_atom_sets\turf_bond_sets\tmcb_sizes` onde `sssr_sizes` = tamanhos da SSSR da libsml ordenados, `urf_*_sets` = conjuntos ordenados (átomos; ligações como pares `u-v`) separados por `;`, e `mcb_sizes` = tamanhos de uma base mínima calculados por um Horton + GF(2) independente (o mesmo algoritmo de `oracle()` validado na investigação de 2026-10-11, transcrito para este arquivo: candidatos de Horton por BFS de cada raiz, ordenação por tamanho, eliminação gaussiana). Moléculas com `V > 400` recebem `mcb_sizes = skip`.

```c
/* Ring oracle dump: libsml ring data + an independent Horton/GF(2) minimum
 * cycle basis, one molecule per line (see README.md for the format). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define MAXV 400

typedef struct { int len; uint64_t* bits; } Cand;
static int cmp_int(const void* a, const void* b) { int x = *(const int*)a, y = *(const int*)b; return (x > y) - (x < y); }
static int cmp_cand(const void* a, const void* b) { return ((const Cand*)a)->len - ((const Cand*)b)->len; }

/* Horton candidates + greedy GF(2): sorted MCB sizes into out; returns count or -1 (skipped). */
static int horton_mcb(const SmilesGraph* g, int* out) {
    int V = g->num_atoms;
    if (V > MAXV) return -1;
    int E = 0;
    int* eid = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* eu = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* ev = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    for (int u = 0; u < V; u++)
        for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++)
            if (u < g->col_indices[k]) { eu[E] = u; ev[E] = g->col_indices[k]; eid[k] = E++; }
    for (int u = 0; u < V; u++)
        for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) {
            int v = g->col_indices[k];
            if (u > v) for (int j = g->row_ptr[v]; j < g->row_ptr[v + 1]; j++)
                if (g->col_indices[j] == u) { eid[k] = eid[j]; break; }
        }
    int comps = 0;
    int* comp = (int*)malloc((size_t)V * sizeof(int));
    int* st = (int*)malloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; i++) comp[i] = -1;
    for (int s = 0; s < V; s++) if (comp[s] < 0) {
        int sp = 0; st[sp++] = s; comp[s] = comps;
        while (sp) { int u = st[--sp];
            for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) { int v = g->col_indices[k];
                if (comp[v] < 0) { comp[v] = comps; st[sp++] = v; } } }
        comps++;
    }
    int R = E - V + comps, got = 0;
    if (R > 0) {
        int W = (E + 63) / 64;
        size_t ncap = (size_t)V * (size_t)E + 1;
        Cand* cs = (Cand*)malloc(ncap * sizeof(Cand));
        uint64_t* pool = (uint64_t*)calloc(ncap * (size_t)W, sizeof(uint64_t));
        int* dist = (int*)malloc((size_t)V * sizeof(int));
        int* par = (int*)malloc((size_t)V * sizeof(int));
        int* pedge = (int*)malloc((size_t)V * sizeof(int));
        int* q = (int*)malloc((size_t)V * sizeof(int));
        char* onx = (char*)malloc((size_t)V);
        size_t n = 0;
        for (int r = 0; r < V; r++) {
            int h = 0, t = 0;
            for (int i = 0; i < V; i++) dist[i] = -1;
            dist[r] = 0; par[r] = -1; pedge[r] = -1; q[t++] = r;
            while (h < t) { int u = q[h++];
                for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) { int v = g->col_indices[k];
                    if (dist[v] < 0) { dist[v] = dist[u] + 1; par[v] = u; pedge[v] = eid[k]; q[t++] = v; } } }
            for (int e = 0; e < E; e++) {
                int x = eu[e], y = ev[e];
                if (dist[x] < 0 || pedge[x] == e || pedge[y] == e) continue;
                memset(onx, 0, (size_t)V);
                for (int a = x; a != -1; a = par[a]) onx[a] = 1;
                int ok = 1;
                for (int b = y; b != r; b = par[b]) if (onx[b]) { ok = 0; break; }
                if (!ok) continue;
                uint64_t* bits = pool + n * (size_t)W;
                bits[e / 64] |= 1ULL << (e % 64);
                for (int a = x; a != r; a = par[a]) bits[pedge[a] / 64] ^= 1ULL << (pedge[a] % 64);
                for (int b = y; b != r; b = par[b]) bits[pedge[b] / 64] ^= 1ULL << (pedge[b] % 64);
                cs[n].len = dist[x] + dist[y] + 1; cs[n].bits = bits; n++;
            }
        }
        qsort(cs, n, sizeof(Cand), cmp_cand);
        uint64_t* basis = (uint64_t*)calloc((size_t)R * (size_t)W, sizeof(uint64_t));
        int* piv = (int*)malloc((size_t)R * sizeof(int));
        uint64_t* tmp = (uint64_t*)malloc((size_t)W * sizeof(uint64_t));
        for (size_t i = 0; i < n && got < R; i++) {
            memcpy(tmp, cs[i].bits, (size_t)W * sizeof(uint64_t));
            for (int b = 0; b < got; b++)
                if (tmp[piv[b] / 64] >> (piv[b] % 64) & 1)
                    for (int w = 0; w < W; w++) tmp[w] ^= basis[(size_t)b * (size_t)W + (size_t)w];
            int p = -1;
            for (int w = 0; w < W && p < 0; w++) if (tmp[w]) p = w * 64 + __builtin_ctzll(tmp[w]);
            if (p < 0) continue;
            for (int b = 0; b < got; b++)
                if (basis[(size_t)b * (size_t)W + (size_t)(p / 64)] >> (p % 64) & 1)
                    for (int w = 0; w < W; w++) basis[(size_t)b * (size_t)W + (size_t)w] ^= tmp[w];
            memcpy(basis + (size_t)got * (size_t)W, tmp, (size_t)W * sizeof(uint64_t));
            piv[got] = p; out[got] = cs[i].len; got++;
        }
        free(cs); free(pool); free(dist); free(par); free(pedge); free(q); free(onx);
        free(basis); free(piv); free(tmp);
    }
    free(eid); free(eu); free(ev); free(comp); free(st);
    qsort(out, (size_t)got, sizeof(int), cmp_int);
    return got;
}

int main(void) {
    static char line[1 << 16];
    static int mcb[4096];
    long idx = -1;
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n\t ")] = 0;
        idx++;
        if (!line[0]) continue;
        SmilesGraph* g = smiles_parse_ex(line, SMILES_PARSE_DETECT_RINGS);
        if (!g) { printf("%ld\tparse_error\n", idx); continue; }
        int U = smiles_urf_count(g);
        double rc = 0;
        for (int u = 0; u < U; u++) rc += smiles_urf_cycle_count(g, u);
        printf("%ld\tok\t%d\t%d\t%.0f\t", idx, g->ring_count, U, rc);
        int* sz = (int*)malloc(((size_t)g->ring_count + 1) * sizeof(int));
        for (int r = 0; r < g->ring_count; r++) sz[r] = g->ring_sizes[r];
        qsort(sz, (size_t)g->ring_count, sizeof(int), cmp_int);
        for (int r = 0; r < g->ring_count; r++) printf("%s%d", r ? "," : "", sz[r]);
        free(sz);
        printf("\t");
        for (int u = 0; u < U; u++) {
            const int* a; int na = smiles_urf_atoms(g, u, &a);
            printf("%s", u ? ";" : "");
            for (int i = 0; i < na; i++) printf("%s%d", i ? "," : "", a[i]);
        }
        printf("\t");
        for (int u = 0; u < U; u++) {
            const int* b; int nb = smiles_urf_bonds(g, u, &b);
            printf("%s", u ? ";" : "");
            for (int i = 0; i < nb; i++) {
                int s = b[i], x = smiles__ring_slot_src(g, s), y = g->col_indices[s];
                printf("%s%d-%d", i ? "," : "", x < y ? x : y, x < y ? y : x);
            }
        }
        printf("\t");
        int k = horton_mcb(g, mcb);
        if (k < 0) printf("skip");
        else for (int i = 0; i < k; i++) printf("%s%d", i ? "," : "", mcb[i]);
        printf("\n");
        smiles_graph_free(g);
    }
    return 0;
}
```

- [ ] **Step 2: `compare_rdl.py`**

```python
"""Compare libsml ring data (dump_rings output) with RingDecomposerLib via
RDKit FindRingFamilies (test oracle only; never GetSSSR/GetSymmSSSR).

usage: python3 compare_rdl.py SMILES_FILE DUMP_FILE OUT_DIR [--jobs N]
"""
import sys, os, multiprocessing as mp
from rdkit import Chem, RDLogger
from rdkit.Chem import rdmolops

RDLogger.DisableLog("rdApp.*")


def rdl_data(smi):
    m = Chem.MolFromSmiles(smi, sanitize=False)
    if m is None:
        return None
    m.UpdatePropertyCache(False)
    rdmolops.FindRingFamilies(m)
    ri = m.GetRingInfo()
    nu = m.GetNumBonds() - m.GetNumAtoms() + len(Chem.GetMolFrags(m))
    atoms = sorted(tuple(sorted(f)) for f in ri.AtomRingFamilies())
    bonds = []
    for f in ri.BondRingFamilies():
        pairs = []
        for b in f:
            bd = m.GetBondWithIdx(b)
            u, v = bd.GetBeginAtomIdx(), bd.GetEndAtomIdx()
            pairs.append((min(u, v), max(u, v)))
        bonds.append(tuple(sorted(pairs)))
    return nu, ri.NumRingFamilies(), ri.NumRelevantCycles(), atoms, sorted(bonds), m.GetNumAtoms()


def compare(args):
    smi, dump = args
    f = dump.rstrip("\n").split("\t")
    if f[1] != "ok":
        return ("libsml_parse_error", smi, "")
    r = rdl_data(smi)
    if r is None:
        return ("rdkit_unreadable", smi, "")
    nu, nurf, nrc, atoms, bonds, natoms = r
    lib_nu, lib_nurf, lib_nrc = int(f[2]), int(f[3]), int(float(f[4]))
    sssr = f[5]
    lib_atoms = sorted(tuple(int(x) for x in s.split(",")) for s in f[6].split(";")) if f[6] else []
    lib_bonds = sorted(tuple(tuple(int(y) for y in p.split("-")) for p in s.split(",")) for s in f[7].split(";")) if f[7] else []
    problems = []
    if lib_nu != nu: problems.append(f"nu {lib_nu}!={nu}")
    if lib_nurf != nurf: problems.append(f"urf {lib_nurf}!={nurf}")
    if lib_nrc != nrc: problems.append(f"rc {lib_nrc}!={nrc}")
    if lib_atoms != atoms: problems.append("urf atom sets differ")
    if lib_bonds != bonds: problems.append("urf bond sets differ")
    if f[8] != "skip" and sssr != f[8]: problems.append(f"sssr {sssr} != mcb {f[8]}")
    return ("diverge" if problems else "agree", smi, "; ".join(problems))


def main():
    smi_path, dump_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
    jobs = int(sys.argv[sys.argv.index("--jobs") + 1]) if "--jobs" in sys.argv else os.cpu_count()
    os.makedirs(out, exist_ok=True)
    smiles = [l.strip() for l in open(smi_path) if l.strip()]
    dumps = [l for l in open(dump_path)]
    assert len(smiles) == len(dumps), (len(smiles), len(dumps))
    counts = {}
    with mp.Pool(jobs) as pool, open(os.path.join(out, "divergences.txt"), "w") as dv:
        for status, smi, why in pool.imap(compare, zip(smiles, dumps), chunksize=2000):
            counts[status] = counts.get(status, 0) + 1
            if status != "agree":
                dv.write(f"{status}\t{smi}\t{why}\n")
    with open(os.path.join(out, "summary.txt"), "w") as s:
        for k in sorted(counts):
            s.write(f"{k}={counts[k]}\n")
    print(open(os.path.join(out, "summary.txt")).read())


if __name__ == "__main__":
    main()
```

- [ ] **Step 3: Rodar no ChEMBL completo**

```bash
D=benchmarks/results/ring_oracle_$(date +%F); mkdir -p $D
gcc -std=c99 -O2 -Iinclude -o /tmp/dump_rings benchmarks/ring_oracle/dump_rings.c -lm
/tmp/dump_rings < benchmarks/datasets/chembl/chembl_smiles_only.txt > /tmp/rings_dump.tsv
python3 benchmarks/ring_oracle/compare_rdl.py benchmarks/datasets/chembl/chembl_smiles_only.txt /tmp/rings_dump.tsv $D --jobs 6
```

Expected (aceite da spec 8.4): `summary.txt` com `diverge` **ausente ou 0**, `agree` ≈ 2.854.815 menos `rdkit_unreadable` (reportado). Se houver divergências: **pare a entrega**, investigue com systematic-debugging a partir de `divergences.txt` (comece pelas menores moléculas), corrija com teste novo na suíte adequada (TDD) e repita este step. Não há tolerância.

Mapeamento de átomos: libsml e RDKit numeram átomos na ordem do SMILES; `[H]` explícito e hidrogênios em colchetes viram átomo nos dois. Se `compare_rdl.py` detectar `natoms` diferente do da libsml para alguma molécula, classifique como `atom_mapping_mismatch` (acrescente essa verificação se aparecer) e reporte à parte, sem contar como divergência de anéis.

- [ ] **Step 4: Regressão química (aromaticidade e TPSA antes/depois)**

`chem_regression.py`: compila duas versões de um pequeno programa (`/tmp/chem_old`, `/tmp/chem_new`) que, para cada SMILES, imprime `n_aromatic_atoms\ttpsa` com `SMILES_PARSE_FULL_VALIDATION` + `smiles_properties.h`; a versão "old" usa `git show <BASE>:include/smiles.h` (BASE = commit anterior à Task 6, registrado no ledger) copiado para `/tmp/old_include/`. Gera `chem_regression.txt` com: nº de moléculas com contagem de átomos aromáticos diferente, nº com TPSA diferente (|Δ| > 0,01), as 50 primeiras de cada com o SMILES, e a concordância de contagem aromática com o RDKit (`Chem.MolFromSmiles` sanitizado, `GetIsAromatic`) antes e depois.

```python
"""Before/after chemical regression for the ring-perception change.
usage: python3 chem_regression.py BASE_COMMIT SMILES_FILE OUT_DIR"""
import os, subprocess, sys, tempfile
from rdkit import Chem, RDLogger
RDLogger.DisableLog("rdApp.*")

PROG = r'''
#include <stdio.h>
#include <string.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
int main(void) {
    static char line[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n\t ")] = 0;
        if (!line[0]) { printf("-\t-\n"); continue; }
        SmilesGraph* g = smiles_parse_ex(line, SMILES_PARSE_FULL_VALIDATION);
        if (!g) { printf("-\t-\n"); continue; }
        int ar = 0;
        for (int i = 0; i < g->num_atoms; i++) ar += g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE;
        printf("%d\t%.3f\n", ar, smiles_calculate_tpsa(g));
        smiles_graph_free(g);
    }
    return 0;
}
'''

def build(include_dir, out):
    src = os.path.join(tempfile.gettempdir(), "chem_prog.c")
    open(src, "w").write(PROG)
    subprocess.check_call(["gcc", "-std=c99", "-O2", "-I", include_dir, "-o", out, src, "-lm"])

def run(binary, smi_path):
    with open(smi_path) as f:
        return subprocess.run([binary], stdin=f, capture_output=True, text=True, check=True).stdout.splitlines()

def main():
    base, smi_path, out = sys.argv[1], sys.argv[2], sys.argv[3]
    old_inc = os.path.join(tempfile.gettempdir(), "old_include")
    os.makedirs(old_inc, exist_ok=True)
    for h in ("smiles.h", "smiles_properties.h"):
        data = subprocess.check_output(["git", "show", f"{base}:include/{h}"])
        open(os.path.join(old_inc, h), "wb").write(data)
    build(old_inc, "/tmp/chem_old")
    build("include", "/tmp/chem_new")
    old, new = run("/tmp/chem_old", smi_path), run("/tmp/chem_new", smi_path)
    smiles = [l.strip() for l in open(smi_path)]
    d_ar, d_tp, rd_old, rd_new, rd_n = [], [], 0, 0, 0
    for s, o, n in zip(smiles, old, new):
        if o.startswith("-") or n.startswith("-"):
            continue
        oa, ot = o.split("\t"); na, nt = n.split("\t")
        if oa != na: d_ar.append((s, oa, na))
        if abs(float(ot) - float(nt)) > 0.01: d_tp.append((s, ot, nt))
        m = Chem.MolFromSmiles(s)
        if m is not None:
            ra = sum(a.GetIsAromatic() for a in m.GetAtoms())
            rd_n += 1; rd_old += (ra == int(oa)); rd_new += (ra == int(na))
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "chem_regression.txt"), "w") as f:
        f.write(f"base={base}\nmolecules={len(smiles)}\n")
        f.write(f"aromatic_count_changed={len(d_ar)}\ntpsa_changed={len(d_tp)}\n")
        f.write(f"rdkit_aromatic_agreement_old={rd_old}/{rd_n}\nrdkit_aromatic_agreement_new={rd_new}/{rd_n}\n\n")
        f.write("# first 50 aromatic changes: smiles old new\n")
        for r in d_ar[:50]: f.write("\t".join(r) + "\n")
        f.write("\n# first 50 TPSA changes: smiles old new\n")
        for r in d_tp[:50]: f.write("\t".join(r) + "\n")
    print(open(os.path.join(out, "chem_regression.txt")).read().split("\n\n")[0])

if __name__ == "__main__":
    main()
```

Run: `python3 benchmarks/ring_oracle/chem_regression.py <BASE> benchmarks/datasets/chembl/chembl_smiles_only.txt $D`
Expected: `rdkit_aromatic_agreement_new >= rdkit_aromatic_agreement_old`. Toda mudança listada deve ser explicável como correção (ex.: anel fundido antes absorvido por um ciclo grande); inspecione ao menos as 50 listadas e escreva 3–5 linhas de conclusão no topo de `chem_regression.txt`. Se a concordância com o RDKit cair, **pare** e investigue.

- [ ] **Step 5: `README.md` do oráculo e commit dos resultados**

`benchmarks/ring_oracle/README.md`: propósito (aceite da spec 8.4/8.5), comandos dos Steps 3–4, formato do dump, a regra "RDKit só como oráculo; nunca GetSSSR legado", e o resultado (link para `$D/summary.txt`).

```bash
git add benchmarks/ring_oracle $D
git commit -m "bench(rings): ChEMBL-wide oracle vs RingDecomposerLib and chemical regression report"
```

---

### Task 12: Documentação, atribuição e números pendentes

**Files:**
- Create: `NOTICE`
- Modify: `CHANGELOG.md`, `ROADMAP.md`, `README.md`, `benchmarks/CANONICAL_RESULTS.md`, `papers/thesis/chapters/algorithms_catalog.tex` (~linha 110–130), `papers/sbc_article/main.tex` (linhas da tabela de throughput e parágrafo da linha 91)

- [ ] **Step 1: `NOTICE`**

```
libsml
Copyright (c) 2025-2026 Caio Damasceno Alves. MIT License (see LICENSE).

This repository includes third-party material:

- tests/data/rdl/molecule_*.dimacs: regression graphs from RingDecomposerLib
  (https://github.com/rareylab/RingDecomposerLib, commit 3a7ff93),
  Copyright (c) 2016 University of Hamburg, ZBH - Center for Bioinformatics,
  Niek Andresen, Florian Flachsenberg, Matthias Rarey. BSD-3-Clause; full text
  in tests/data/rdl/LICENSE.

The ring perception algorithm in include/smiles.h is an independent C99
implementation of Vismara (1997) and Kolodzik, Urbaczek & Rarey (2012); its
structure follows the description and source of RingDecomposerLib
(Flachsenberg, Andresen & Rarey, J. Chem. Inf. Model. 57(2):122-126, 2017).
```

- [ ] **Step 2: `CHANGELOG.md` (`[Unreleased]`)**

- *Added*: Unique Ring Families API (`smiles_urf_*`, `smiles_atom_urfs`, `smiles_atom_smallest_ring`, `smiles_bond_smallest_ring`, `smiles_urf_enumerate_cycles`, `smiles_aromaticity_is_approximate`); `SMILES_MALLOC/CALLOC/REALLOC/FREE` allocator hooks; `SMILES_ERR_DUPLICATE_BOND`, `SMILES_ERR_SELF_BOND`.
- *Fixed*: ring perception now returns a true minimum cycle basis (SSSR), deterministic and atom-order independent up to Weisfeiler–Lehman symmetry; no limits on ring size/count (rings > 32 atoms were dropped); no leak when no ring was recorded; no recursion (stack overflow on huge chains); parser rejects self-bonds, duplicate bonds and unclosed ring closures (OpenSMILES).
- *Changed*: aromaticity is evaluated on relevant cycles (sizes 3–8) of every URF; GNN ring features use exact smallest rings — models trained on the old features must be retrained; `SmilesGraph` gained `ring_info` (recompile).
- Remover de *Known issues* os itens de anéis e do parser; manter o do ciclobutadieno.

- [ ] **Step 3: README, ROADMAP, CANONICAL_RESULTS**

- README: nova seção curta "Ring perception" (SSSR + URFs, menor anel exato, 0 divergências vs RingDecomposerLib no ChEMBL 36, link para `benchmarks/ring_oracle/README.md`); manter o † nas linhas de desempenho de anéis/full.
- ROADMAP: mover "Correct ring perception" e "Reject multigraph SMILES" para **Done**; manter "Re-measure ring/full levels" em **Now**.
- `benchmarks/CANONICAL_RESULTS.md`: nota datada no topo das seções de throughput: os níveis `0x03`/`0x07` foram medidos com a percepção de anéis antiga e serão medidos novamente com a máquina ociosa.

- [ ] **Step 4: Tese e paper**

- Tese (`algorithms_catalog.tex`, seção SSSR): substituir a descrição "algoritmo de Hanser baseado em eliminação progressiva de vértices" por: decomposição em componentes biconexos (Hopcroft & Tarjan 1973), famílias de ciclos de Vismara (1997) com BFS em duas passagens, relevância por eliminação gaussiana em GF(2), Unique Ring Families (Kolodzik et al. 2012) seguindo a RingDecomposerLib (Flachsenberg et al. 2017), SSSR gulosa em ordem canônica (refinamento de Weisfeiler–Lehman); validação: 0 divergências contra a RingDecomposerLib no ChEMBL 36 completo, invariância por permutação, 26 grafos de regressão. Acrescentar as entradas BibTeX que faltarem em `papers/bib/references.bib` (Vismara 1997, Kolodzik 2012, Flachsenberg 2017, Hopcroft & Tarjan 1973) com os DOIs da spec.
- Paper SBC (`main.tex`): na tabela de throughput, marcar as linhas "+ Percepção de anéis (SSSR)" e "Completo" com nota de rodapé "medido com a implementação anterior de percepção de anéis; nova medição pendente"; no parágrafo da linha ~91, trocar "detecção SSSR" pela descrição correta em uma frase.

Run: `make papers-sbc > /tmp/p.out 2>&1; grep -c "^!" papers/sbc_article/main.log; make papers-thesis > /tmp/q.out 2>&1; grep -c "^!" papers/thesis/main.log`
Expected: `0` e `0`.

- [ ] **Step 5: Commit**

```bash
git add NOTICE CHANGELOG.md ROADMAP.md README.md benchmarks/CANONICAL_RESULTS.md papers
git commit -m "docs(rings): document SSSR/URF ring perception, attribution and pending re-measurement"
```

---

### Task 13 (deferida — só com a máquina ociosa): Nova medição de desempenho

Não executar neste ciclo. Quando o mantenedor confirmar que a máquina está ociosa: rodar o harness canônico (`benchmarks/CANONICAL_RESULTS.md`, níveis `0x03` e `0x07`, 1 e 12 threads, mediana de 3), atualizar CANONICAL_RESULTS, README, paper e tese, e remover os †.
