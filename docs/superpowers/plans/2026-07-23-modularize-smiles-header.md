# Modularização do smiles.h — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Separar `include/smiles.h` (6.041 linhas) em quatro headers header-only opcionais (padrão stb) — core parser + algoritmos de rede + propriedades químicas + i18n/a11y — sem mudar comportamento algum.

**Architecture:** Extração incremental por subtração. Criam-se três headers opt-in (`smiles_algorithms.h`, `smiles_properties.h`, `smiles_i18n.h`) movendo código para fora de `smiles.h`; o que sobra é o core. Cada módulo inclui `smiles.h` para os tipos e guarda sua implementação atrás de `SMILES_<MOD>_IMPLEMENTATION`. `make test` (ASan/UBSan) valida cada passo.

**Tech Stack:** C99 header-only (stb-style), GNU Make, GCC, AddressSanitizer/UBSan, Valgrind.

## Global Constraints

- **Zero mudança de comportamento.** É pura movimentação de código; nenhum algoritmo, fórmula ou fluxo muda. Mesmos resultados de parsing, propriedades, algoritmos e i18n.
- **`make test` deve ficar 100% verde após CADA task** (roda com `-fsanitize=address -fsanitize=undefined`). Um teste vermelho = task não concluída.
- **Padrão de cada módulo opt-in** (`smiles_algorithms.h`, `smiles_properties.h`, `smiles_i18n.h`):
  ```c
  #ifndef SMILES_<MOD>_H
  #define SMILES_<MOD>_H
  #include "smiles.h"
  /* declarações públicas do módulo */
  #ifdef SMILES_<MOD>_IMPLEMENTATION
  /* implementação + statics locais do módulo */
  #endif
  #endif
  ```
- **Padrão do consumidor:** definir os macros de IMPLEMENTATION necessários ANTES dos includes; incluir os headers de módulo (que já puxam `smiles.h`). Exemplo:
  ```c
  #define SMILES_IMPLEMENTATION
  #define SMILES_ALGORITHMS_IMPLEMENTATION
  #include "smiles_algorithms.h"   /* já inclui smiles.h */
  ```
- **Static cruzando fronteira:** se o linker acusar `undefined reference` a um helper `static` que ficou em outro módulo, promover esse helper a função interna do core, declarada em `smiles.h` e definida no bloco de implementação do core, com nome `smiles__<nome>` (duplo underscore).
- **Sem novas features.** Proibido adicionar/alterar funcionalidade.
- Idioma: PT-BR em texto, EN em código/commits.

---

### Task 0: Include guard no core + remover parser legado morto

**Files:**
- Modify: `include/smiles.h` (topo: include guard; remover bloco `#if 0`)

**Interfaces:**
- Produces: `smiles.h` com `#ifndef SMILES_H / #define SMILES_H / ... / #endif`, permitindo inclusão múltipla pelos módulos opt-in.

- [ ] **Step 1: Confirmar baseline verde**

```bash
cd /home/caio/Desktop/libsml
make test 2>&1 | tail -3
```
Expected: termina sem erro (todos os testes passam). Se algo falhar, PARAR e reportar antes de mexer.

- [ ] **Step 2: Envolver smiles.h em include guard**

No início de `include/smiles.h` (após o comentário de cabeçalho, antes de qualquer `#include`/código), inserir:
```c
#ifndef SMILES_H
#define SMILES_H
```
No final do arquivo (última linha), inserir:
```c
#endif /* SMILES_H */
```

- [ ] **Step 3: Remover o bloco de parser legado morto**

Localizar o bloco morto e removê-lo por completo:
```bash
grep -n "Legacy implementation (unused" include/smiles.h
grep -n "^#if 0" include/smiles.h
```
Remover do `#if 0` (com o comentário "Legacy implementation (unused, kept for reference)") até o `#endif` correspondente que o fecha. Confirmar que é o bloco do `smiles_parse_old` (não outro `#if 0`).

- [ ] **Step 4: Rebuild e verificar verde**

```bash
make test 2>&1 | tail -3
```
Expected: todos os testes passam (comportamento idêntico; guard e remoção de dead code não mudam nada).

- [ ] **Step 5: Commit**

```bash
git add include/smiles.h
git commit -m "refactor(smiles): add include guard, drop dead legacy parser block"
```

---

### Task 1: Extrair algoritmos de rede → smiles_algorithms.h

**Files:**
- Create: `include/smiles_algorithms.h`
- Modify: `include/smiles.h` (remover declarações + implementações dos algoritmos)
- Modify: consumidores de algoritmos (ver Step 4)

**Interfaces:**
- Consumes: tipos do core (`SmilesGraph`, etc.) via `#include "smiles.h"`.
- Produces: header opt-in com PageRank, betweenness, degree/closeness centrality, clustering, community detection (Louvain), shortest paths, Shannon/graph entropy, substructure search e canonicalização de Morgan, atrás de `SMILES_ALGORITHMS_IMPLEMENTATION`.

- [ ] **Step 1: Criar o esqueleto do header**

Criar `include/smiles_algorithms.h`:
```c
#ifndef SMILES_ALGORITHMS_H
#define SMILES_ALGORITHMS_H

#include "smiles.h"

/* ===== DECLARATIONS (moved from smiles.h) ===== */

#ifdef SMILES_ALGORITHMS_IMPLEMENTATION

/* ===== IMPLEMENTATION (moved from smiles.h) ===== */

#endif /* SMILES_ALGORITHMS_IMPLEMENTATION */
#endif /* SMILES_ALGORITHMS_H */
```

- [ ] **Step 2: Mover as DECLARAÇÕES dos algoritmos**

Do bloco de API pública de `smiles.h`, recortar as declarações (protótipos + comentários Doxygen) das funções de algoritmos e colar na seção DECLARATIONS do novo header. Identificar por:
```bash
grep -nE "smiles_molecular_pagerank|smiles_betweenness|smiles_degree_centrality|smiles_closeness|smiles_clustering|smiles_communit|smiles_shortest|smiles_shannon|smiles_graph_entropy|smiles_substructure|smiles_canonical|morgan" include/smiles.h
```
Mover apenas os protótipos dessas funções (mantê-los idênticos).

- [ ] **Step 3: Mover as IMPLEMENTAÇÕES + statics dos algoritmos**

Recortar de `smiles.h` (região das seções `GRAPH ALGORITHMS - CENTRALITY MEASURES`, `BETWEENNESS CENTRALITY`, `SHANNON ENTROPY`, `SUBSTRUCTURE SEARCH`, `DEGREE & CLOSENESS CENTRALITY`, `GRAPH ENTROPY & CHIRALITY`, `CLUSTERING COEFFICIENTS`, `COMMUNITY DETECTION`, `SHORTEST PATHS`, `CANONICALIZATION`) os corpos das funções **e os `static` helpers usados só por elas**, colando na seção IMPLEMENTATION do novo header. Preservar a ordem interna e os corpos idênticos.

Localizar as fronteiras de seção:
```bash
grep -nE "===== (GRAPH ALGORITHMS|BETWEENNESS|SHANNON|SUBSTRUCTURE|DEGREE|GRAPH ENTROPY|CLUSTERING|COMMUNITY|SHORTEST PATHS|CANONICALIZATION)" include/smiles.h
```

- [ ] **Step 4: Atualizar consumidores de algoritmos**

Em cada arquivo abaixo, adicionar `#define SMILES_ALGORITHMS_IMPLEMENTATION` junto ao `#define SMILES_IMPLEMENTATION` existente e trocar/duplicar o include para `#include "smiles_algorithms.h"` (mantendo o include de `smiles.h` se já houver — o guard evita duplicação):
`tests/unit/test_pagerank.c`, `tests/unit/test_betweenness.c`, `tests/unit/test_clustering.c`, `tests/unit/test_communities.c`, `tests/unit/test_degree_closeness.c`, `tests/unit/test_graph_entropy.c`, `tests/unit/test_shortest_paths.c`, `tests/unit/test_main.c`, `benchmarks/src/benchmark_canonicalization.c`, e qualquer `debug_single_atom_pr.c`.

Verificar exatamente quais funções cada um usa e como inclui hoje:
```bash
grep -nE "#define SMILES_IMPLEMENTATION|#include \"smiles" tests/unit/test_pagerank.c
```

- [ ] **Step 5: Rebuild e verificar verde**

```bash
make test 2>&1 | tail -5
```
Expected: 100% verde. Se houver `undefined reference` a um `static` que ficou no core, aplicar a regra de promoção `smiles__*` (Global Constraints) e repetir. Se um consumidor de algoritmos não estava na lista do Step 4, o build falha ao compilá-lo — adicionar o include e repetir.

- [ ] **Step 6: Commit**

```bash
git add include/smiles.h include/smiles_algorithms.h tests/ benchmarks/
git commit -m "refactor(smiles): extract graph algorithms into smiles_algorithms.h"
```

---

### Task 2: Extrair descritores químicos → smiles_properties.h

**Files:**
- Create: `include/smiles_properties.h`
- Modify: `include/smiles.h` (remover declarações + implementações de propriedades)
- Modify: consumidores de propriedades (ver Step 3)

**Interfaces:**
- Consumes: tipos do core via `#include "smiles.h"`; hibridização usa `smiles_detect_rings`/`smiles_detect_aromaticity` do core.
- Produces: header opt-in com `smiles_atom_hybridization`, `smiles_atom_total_hydrogens`, `smiles_calculate_logp`, `smiles_calculate_tpsa`, `smiles_calculate_molecular_weight`, `smiles_count_hbd`, `smiles_count_hba`, `smiles_check_lipinski`, atrás de `SMILES_PROPERTIES_IMPLEMENTATION`.

- [ ] **Step 1: Criar o esqueleto do header** (mesmo padrão da Task 1, trocando `ALGORITHMS`→`PROPERTIES`).

- [ ] **Step 2: Mover DECLARAÇÕES das propriedades**

Recortar do bloco de API de `smiles.h` os protótipos de: `smiles_atom_hybridization` (linha ~354), `smiles_atom_total_hydrogens` (~379), `smiles_calculate_logp` (~439), `smiles_calculate_tpsa` (~457), `smiles_calculate_molecular_weight` (~468), `smiles_count_hbd` (~478), `smiles_count_hba` (~488), e o protótipo de `smiles_check_lipinski`. Colar na seção DECLARATIONS do novo header.

- [ ] **Step 3: Mover IMPLEMENTAÇÕES + statics das propriedades**

Recortar de `smiles.h` os corpos (por função, pois estão intercalados com a11y): `smiles_atom_hybridization` (~5181), `smiles_atom_total_hydrogens` (~5241), `smiles_calculate_logp` (~5533), `smiles_calculate_tpsa` (~5606), `smiles_calculate_molecular_weight` (~5767), `smiles_count_hbd` (~5846), `smiles_count_hba` (~5902), `smiles_check_lipinski`, e os `static` usados só por eles. Colar na IMPLEMENTATION do novo header.

- [ ] **Step 4: Atualizar consumidores de propriedades**

Adicionar `#define SMILES_PROPERTIES_IMPLEMENTATION` + `#include "smiles_properties.h"` em:
`tests/unit/test_hybridization.c`, `tests/unit/test_lipinski.c`, `tests/test_implicit_h.c`, `tests/unit/test_fast_parse.c`, `benchmarks/src/benchmark_hybridization.c`, `benchmarks/src/benchmark_properties.c`, `benchmarks/src/benchmark_stdin.c`, `benchmarks/src/benchmark_stdin_malloc.c`, `benchmarks/src/benchmark_stdin_omp.c`, `benchmarks/src/benchmark_stdin_batch.c`. Também `tests/unit/test_logp.c` e `tests/unit/test_tpsa.c` se existirem como alvos.

Confirmar a lista real de quem usa propriedades:
```bash
grep -rlE "calculate_logp|calculate_tpsa|molecular_weight|lipinski|hybridization|total_hydrogens|count_hb" tests/ benchmarks/ examples/ | grep "\.c$"
```

- [ ] **Step 5: Rebuild e verificar verde**

```bash
make test 2>&1 | tail -5
```
Expected: 100% verde. Tratar `undefined reference` a static com a regra de promoção. `benchmark_stdin_batch` (usado no bench de parse) deve continuar compilando.

- [ ] **Step 6: Commit**

```bash
git add include/smiles.h include/smiles_properties.h tests/ benchmarks/
git commit -m "refactor(smiles): extract chemical descriptors into smiles_properties.h"
```

---

### Task 3: Extrair i18n + a11y → smiles_i18n.h

**Files:**
- Create: `include/smiles_i18n.h`
- Modify: `include/smiles.h` (remover i18n/a11y)
- Modify: `tests/unit/test_i18n.c`, `examples/example_i18n_a11y.c`

**Interfaces:**
- Consumes: tipos do core (`SmilesGraph`, `SmilesError`) via `#include "smiles.h"`.
- Produces: header opt-in com `smiles_strerror`, `smiles_describe_structure` e helpers de descrição/leitores de tela, atrás de `SMILES_I18N_IMPLEMENTATION`.

- [ ] **Step 1: Criar o esqueleto do header** (padrão, `I18N`).

- [ ] **Step 2: Mover DECLARAÇÕES**

Recortar do bloco de API de `smiles.h` os protótipos de `smiles_strerror` (~967) e `smiles_describe_structure` (~991) e quaisquer helpers públicos de a11y. Colar na DECLARATIONS do novo header.

- [ ] **Step 3: Mover IMPLEMENTAÇÕES + tabelas + statics**

Recortar de `smiles.h`:
- Seção `INTERNATIONALIZATION (i18n)` (~1007–2208): `smiles_strerror` (~1066) e as tabelas de mensagens de erro em 3 idiomas.
- Seção `ACCESSIBILITY (a11y)` (~4904–5981) **exceto** as funções de propriedade já movidas na Task 2: `smiles_describe_structure` (~4947) e seus helpers.
Colar na IMPLEMENTATION do novo header. Cuidado para não mover código de propriedade que ficou intercalado (já saiu na Task 2).

- [ ] **Step 4: Atualizar consumidores**

Adicionar `#define SMILES_I18N_IMPLEMENTATION` + `#include "smiles_i18n.h"` em `tests/unit/test_i18n.c` e `examples/example_i18n_a11y.c`.

- [ ] **Step 5: Rebuild e verificar verde**

```bash
make test 2>&1 | tail -5
```
Expected: 100% verde (test_i18n passa).

- [ ] **Step 6: Provar que o core é autossuficiente**

Criar um teste mínimo temporário e compilá-lo só com o core (sem módulos):
```bash
printf '#define SMILES_IMPLEMENTATION\n#include "smiles.h"\nint main(void){SmilesGraph*g=smiles_parse("CCO");int n=g?g->num_atoms:0;smiles_graph_free(g);return n==3?0:1;}\n' > /tmp/core_only.c
gcc -std=c99 -Wall -Wextra -Iinclude -o /tmp/core_only /tmp/core_only.c -lm && /tmp/core_only && echo "CORE autossuficiente OK"
```
Expected: compila sem warning e imprime "CORE autossuficiente OK" (nenhuma referência a símbolo de módulo opt-in). Remover `/tmp/core_only*` depois.

- [ ] **Step 7: Commit**

```bash
git add include/smiles.h include/smiles_i18n.h tests/ examples/
git commit -m "refactor(smiles): extract i18n + a11y into smiles_i18n.h; core is self-contained"
```

---

### Task 4: Remover stubs mortos e finalizar build

**Files:**
- Delete: `src/parser.c`, `src/graph.c`, `src/tokenizer.c`
- Modify: `Makefile` (remover `CORE_SRC` das linhas de compilação)

**Interfaces:**
- Consumes: nada novo.
- Produces: build sem os objetos vazios; alvos de teste compilam os `.c` diretamente (a implementação vem dos headers via os guards).

- [ ] **Step 1: Confirmar que os stubs são vazios**

```bash
wc -l src/parser.c src/graph.c src/tokenizer.c
grep -L "SMILES_IMPLEMENTATION" src/parser.c src/graph.c src/tokenizer.c
```
Expected: ~11–12 linhas cada e nenhum define `SMILES_IMPLEMENTATION` (são stubs; produzem objeto vazio).

- [ ] **Step 2: Remover `$(CORE_SRC)` das regras do Makefile**

Editar o `Makefile`: em cada regra de teste/benchmark que compila com `$(CORE_SRC)`, remover `$(CORE_SRC)` da linha (o `.c` já traz a implementação via headers). Também remover a definição da variável `CORE_SRC`.
```bash
grep -nE "CORE_SRC" Makefile
```

- [ ] **Step 3: Deletar os stubs**

```bash
git rm src/parser.c src/graph.c src/tokenizer.c
```

- [ ] **Step 4: Rebuild total e verificar verde**

```bash
make clean && make test 2>&1 | tail -5
```
Expected: tudo compila e 100% verde sem os stubs nem `CORE_SRC`.

- [ ] **Step 5: Memcheck**

```bash
make memcheck 2>&1 | tail -15
```
Expected: sem vazamentos ("All heap blocks were freed" ou equivalente / 0 errors).

- [ ] **Step 6: Commit**

```bash
git add Makefile
git commit -m "build: drop empty src stubs and CORE_SRC; header-only modules are self-contained"
```

---

## Notas de execução

- As tasks são **sequenciais** (cada uma subtrai de `smiles.h`); não paralelizar.
- Se em qualquer task o `make test` ficar vermelho e a causa não for óbvia (static a promover ou consumidor esquecido), PARAR e investigar antes de prosseguir — a regra é nunca acumular vermelho.
- Ao final: os `docs/` (CLAUDE.md, README) que dizem "single file `smiles.h`" podem ganhar uma nota sobre os headers opcionais, mas isso é fora do escopo deste plano (refactor) e fica para um passo de documentação posterior.
