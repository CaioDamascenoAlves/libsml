# Modularização do smiles.h em headers opcionais (stb-style)

**Data:** 2026-07-23
**Autor:** Caio Damasceno Alves (com Claude Code)
**Tipo:** Refactor estrutural (movimentação de código, zero mudança de comportamento)

## 1. Problema

`include/smiles.h` tem **6.041 linhas**. Apenas ~2.000 são o parser SMILES em si;
o restante é network science (PageRank, Louvain, Brandes...) e i18n/a11y —
~65% do arquivo não é parsing. Isso dilui a legibilidade e a mensagem de "parser
objetivo e enxuto". Ao mesmo tempo, o deployment single-file (copiar um header) é
um argumento central de portabilidade reforçado nos papers.

## 2. Objetivo

Separar `smiles.h` em **quatro headers header-only opcionais** (padrão stb), de
modo que:
- O core (`smiles.h`) seja um parser enxuto (~2.000 linhas), copiável isoladamente.
- Algoritmos de rede, propriedades químicas e i18n/a11y sejam **opt-in**.
- O deployment single-file-copy seja preservado para o core.
- **Nenhum comportamento mude** — é pura reorganização; `make test` permanece 100% verde.

## 3. Descoberta de viabilidade (já verificada)

- `src/parser.c`, `src/graph.c`, `src/tokenizer.c` são **stubs vazios** (11–12
  linhas, só `#include`). A implementação vem inteira do header; cada consumidor
  define `SMILES_IMPLEMENTATION` e inclui `smiles.h`. O padrão stb já é o modelo
  de facto.
- **Sem dependências "pra cima"**: o código do core não chama funções de
  algoritmos/propriedades/i18n (as referências fora das seções são declarações da
  API ou exemplos Doxygen).
- Helpers `static` agrupam-se por seção (17 em algoritmos, 6 em validação/anéis,
  etc.), sugerindo poucos (ou nenhum) cruzamentos de fronteira.

## 4. Arquitetura alvo

### 4.1 `smiles.h` — CORE (parser)
Tipos e enums (`SmilesGraph`, `SmilesAtom`, `SmilesBondType`, `SmilesError`,
`SmilesParseFlags`, `SmilesArena`, `SmilesAromaticity`, `SmilesHybridization`,
`SmilesStereo`, etc.), e as funções:
- Parsing: `smiles_parse`, `smiles_parse_ex`, `smiles_parse_into`,
  `smiles_graph_free`, `smiles_validate`, `smiles_atom_count`,
  `smiles_bond_count`, `smiles_print_graph`.
- Tokenizer (interno).
- Validação química: `smiles_validate_valence`.
- Percepção de anéis: `smiles_detect_rings`.
- Aromaticidade: `smiles_detect_aromaticity`.
- Arena: `smiles_arena_init`, `smiles_arena_alloc`, `smiles_arena_reset`,
  `smiles_arena_destroy`.
- Guard: `SMILES_IMPLEMENTATION`. Dependências: apenas libc.

### 4.2 `smiles_algorithms.h` — network science (opt-in)
Seções atuais ~2964–4745: PageRank (`smiles_molecular_pagerank`), betweenness de
Brandes, degree/closeness centrality, clustering coefficients, community detection
(Louvain), shortest paths (BFS), Shannon/graph entropy, substructure search
(VF2-inspired) e canonicalização de Morgan — mais os ~17 statics dessa região.
- Guard: `SMILES_ALGORITHMS_IMPLEMENTATION`. Dependência: `smiles.h`.

### 4.3 `smiles_properties.h` — descritores químicos (opt-in)
Implementações em ~5181–5960: `smiles_atom_hybridization`,
`smiles_atom_total_hydrogens`, `smiles_calculate_logp`, `smiles_calculate_tpsa`,
`smiles_calculate_molecular_weight`, `smiles_count_hbd`, `smiles_count_hba`,
`smiles_check_lipinski` — mais seus statics.
- Guard: `SMILES_PROPERTIES_IMPLEMENTATION`. Dependência: `smiles.h`
  (hibridização chama `smiles_detect_rings`/`smiles_detect_aromaticity` do core).

### 4.4 `smiles_i18n.h` — internacionalização + acessibilidade (opt-in)
Seção i18n (1007–2208): `smiles_strerror` e tabelas de erro em 3 idiomas.
Seção a11y (4904–5981, exceto as funções de propriedade): `smiles_describe_structure`
e helpers de descrição/leitores de tela.
- Guard: `SMILES_I18N_IMPLEMENTATION`. Dependência: `smiles.h`.

### 4.5 Padrão de cada módulo opt-in
```c
#ifndef SMILES_ALGORITHMS_H
#define SMILES_ALGORITHMS_H
#include "smiles.h"                 /* tipos do core */
/* --- declarações públicas do módulo --- */
#ifdef SMILES_ALGORITHMS_IMPLEMENTATION
/* --- implementação + statics locais do módulo --- */
#endif
#endif /* SMILES_ALGORITHMS_H */
```
`smiles.h` também ganha include guard próprio (`SMILES_H`) para permitir inclusão
múltipla pelos módulos.

### 4.6 Uso pelo consumidor
```c
/* só parsing */
#define SMILES_IMPLEMENTATION
#include "smiles.h"

/* parsing + algoritmos de rede */
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"      /* já puxa smiles.h */
```

## 5. Statics compartilhados entre fronteiras

Qualquer helper `static` usado por mais de um módulo é **promovido a função
interna do core**, declarada em `smiles.h` com convenção de nome `smiles__<nome>`
(duplo underscore = "interno, não faça parte da API pública"), e definido no bloco
de implementação do core. A investigação indica que serão poucos ou nenhum; a
identificação exata ocorre na implementação, guiada por erros de linker
(`undefined reference` / `defined but not used`).

## 6. Atualização de consumidores e build

Consumidores que passam a precisar de header adicional (mapeados por uso):
- **Algoritmos** (`+ smiles_algorithms.h`): `test_pagerank`, `test_betweenness`,
  `test_clustering`, `test_communities`, `test_degree_closeness`,
  `test_graph_entropy`, `test_shortest_paths`, `test_main`,
  `benchmark_canonicalization`, `debug_single_atom_pr`.
- **Propriedades** (`+ smiles_properties.h`): `test_hybridization`,
  `test_lipinski`, `test_implicit_h`, `test_fast_parse`, `benchmark_hybridization`,
  `benchmark_properties`, `benchmark_stdin`, `benchmark_stdin_malloc`,
  `benchmark_stdin_omp`, `benchmark_stdin_batch`.
- **i18n/a11y** (`+ smiles_i18n.h`): `test_i18n`, `example_i18n_a11y`.
- Consumidores que usam vários módulos incluem vários headers.

Build: remover os stubs `src/parser.c`, `src/graph.c`, `src/tokenizer.c` e a
variável `CORE_SRC` do Makefile (são objetos vazios inúteis). Alvos de teste que
usam módulos opt-in passam a definir o guard correspondente no próprio `.c`.

## 7. Limpeza incluída

- Remover o bloco `#if 0 ... #endif` do parser legado morto (em `smiles.h`).
- Não introduzir novas features nem alterar algoritmos.

## 8. Verificação

- **Rede de segurança:** `make test` (com AddressSanitizer + UBSan) deve permanecer
  **100% verde** após a extração de cada módulo. Existem testes por módulo
  (`test_pagerank`, `test_logp`, `test_i18n`, ...), então a quebra de um módulo é
  detectada pelo seu teste.
- **Ordem incremental:** extrair um módulo por vez, na ordem
  algoritmos → propriedades → i18n/a11y (deixando o core por último, por subtração),
  rodando `make test` após cada extração. O core só é declarado "pronto" quando
  compila e passa isolado (`#include "smiles.h"` sem os outros).
- `make memcheck` (Valgrind) ao final para confirmar ausência de vazamentos.
- Verificar que um `.c` mínimo que só faz `#include "smiles.h"` compila sem
  referências a símbolos dos módulos opt-in (prova de que o core é autossuficiente).

## 9. Critérios de sucesso

1. Quatro headers: `smiles.h` (~2.000 linhas), `smiles_algorithms.h`,
   `smiles_properties.h`, `smiles_i18n.h`, cada um header-only com guard próprio.
2. `smiles.h` compila e passa em testes **sozinho**, sem os módulos opt-in.
3. `make test` 100% verde; `make memcheck` limpo.
4. Nenhuma mudança de comportamento (mesmos resultados de parsing, propriedades,
   algoritmos e i18n de antes).
5. Deployment single-file-copy do core preservado.

## 10. Riscos e mitigação

- **Statics cruzando fronteira** → promover a `smiles__*` no core (§5); guiado pelo
  linker.
- **Ordem de dependência de tipos** → cada módulo inclui `smiles.h`; include guards
  evitam redefinição.
- **Consumidor esquecido** → `make test`/build falha em compilar; corrige-se o
  include. A lista da §6 é exaustiva para o repo atual.
- **Escopo inchar** → proibido alterar comportamento; apenas mover código e ajustar
  includes/Makefile.
