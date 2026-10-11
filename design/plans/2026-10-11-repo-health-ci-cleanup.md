# Saúde do Repositório: CI, Limpeza, Comunidade e Release — Plano de Implementação

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Levar o repositório `CaioDamascenoAlves/libsml` de "depósito privado" a projeto publicável: CI que realmente testa a biblioteca, árvore limpa de artefatos sem valor, arquivos de comunidade e citação, e um primeiro release `v0.1.0` público — em entregas revisadas uma a uma.

**Architecture:** O trabalho é dividido em 5 entregas (E1–E5), cada uma independente, verificável e encerrada por uma revisão. E1 (CI) vem primeiro porque passa a validar todas as entregas seguintes. E4 (correção SSSR/URF) tem spec e plano próprios e é apenas um pré-requisito de E5 aqui. Tudo que é visível externamente (push, PRs, visibilidade, release) exige confirmação explícita do mantenedor no momento da execução.

**Tech Stack:** GNU Make, gcc/clang com ASan/UBSan, Valgrind, GitHub Actions (`actions/checkout@v4`, `actions/upload-artifact@v4`, `xu-cheng/latex-action@v3`), `gh` CLI, LaTeX (pdflatex/latexmk).

**Spec:** não há spec formal; este plano argumenta a partir da auditoria de saúde do repositório feita em 2026-10-11 (achados reproduzidos na seção "Contexto") e das decisões do mantenedor na mesma data: (1) começar pelo CI; (2) limpar o repositório de tudo que não tem valor; (3) tornar público só depois de revisões e entregas.

## Contexto (achados da auditoria, verificados)

- Repositório **privado**, sem descrição/topics, 0 stars/forks/views. `master` local 2+ commits à frente de `origin/master`, sem push.
- **Nenhuma tag nem release.** Versão só no comentário `include/smiles.h:6` (`Version: 0.1.0`).
- `.github/workflows/ci.yml` dispara em `main` (o branch é `master`) → **nunca rodou**; só compila a tese; usa `upload-artifact@v3` (falha desde 2025-01-30). **Nada testa a biblioteca C.**
- `make memcheck` está quebrado: depende de `test`, cujos binários usam ASan, incompatível com Valgrind. Verificado: os testes compilados **sem** sanitizers passam limpos no Valgrind (`test_main`, `test_valence`, `test_sssr`, `test_multifragment`).
- UBSan por padrão só imprime e segue com exit 0. Verificado: `make test` com `-fno-sanitize-recover=all` passa (nenhum UB latente hoje).
- Tese compila limpa a partir de checkout novo (111 páginas); depende de `../../benchmarks/results/plots/stats_table.tex`, então o CI precisa do checkout completo. Paper SBC compila limpo desde `3d190aa`.
- `clang` **não** está instalado localmente; o job clang só é verificável no CI.
- Higiene: 9 ELFs versionados; Tox21 duplicado 3× (mesmo blob); `.gitignore` com comentários inline inválidos (linhas 75–76) e regras duplicadas; material de sessões de IA espalhado (`archive/`, `agents/`, `.gemini/`, `dr/`, `docs/superpowers/`, `benchmarks/investigation/`, `benchmarks/archive/`).
- `community/profile`: 42%. Faltam CITATION.cff, CHANGELOG, SECURITY, CODE_OF_CONDUCT, templates, .editorconfig. `GOVERNANCE.md` é na verdade um guia de agentes de IA.
- Autoria em 5 identidades: `caio <CaioDamascenoAlves>` (e-mail inválido, 65 commits), `git stash <CaioDamascenoAlves>`, dois e-mails UFOP/noreply e o bot do Copilot.
- 2 PRs draft do Copilot (#1, #2) abandonados desde 2026-02-05.

## Global Constraints

- C: ANSI C99, `-std=c99 -Wall -Wextra -pedantic`; zero dependências de runtime; nenhuma mudança de comportamento da biblioteca neste plano (exceto a macro de versão, puramente aditiva).
- Commits: conventional commits com escopo, em inglês, terminando com `Co-Authored-By: Claude Opus 5.5 (1M context) <noreply@anthropic.com>`.
- Sem emojis em nenhum arquivo novo ou editado.
- Idioma: arquivos públicos de comunidade (README, CONTRIBUTING, SECURITY, CODE_OF_CONDUCT, CHANGELOG, templates) em **inglês**; docs pt-BR/es existentes ficam como estão.
- Nada é publicado, empurrado, fechado ou tornado público sem confirmação explícita do mantenedor no passo correspondente (marcados com **[CONFIRMAR]**).
- Deleções removem da árvore, não do histórico (sem reescrita de histórico: o pack tem 5,1 MB, aceitável).
- Specs e planos de engenharia passam a viver em `design/specs/` e `design/plans/` (fora de `docs/`, que é a fonte do site VitePress).
- Afiliação do autor: **Pesquisador Independente** (sem vínculo institucional com a UFOP) em CITATION.cff e afins.
- E-mail público do autor: o noreply do GitHub `83442511+CaioDamascenoAlves@users.noreply.github.com` (não expor e-mail pessoal nem institucional).

## Review Focus

- **Job clang falhando por warnings** que o gcc não emite (clang ausente localmente): esperado é corrigir os warnings no código, nunca afrouxar `-Werror`. Coberto pela Task 3, Step 5.
- **Teste que imprime `[FAIL]` mas sai 0** voltando a aparecer: o CI só detecta via exit code. Coberto pela Task 1 (UBSan estrito) e já resolvido para os testes atuais em `c52155b`; a Task 2 acrescenta checagem de exit do Valgrind (`--error-exitcode=1`).
- **Referência quebrada após deleção** (Makefile, README, tese apontando para arquivo removido): todo arquivo removido passa por `git grep` antes; a Task 6, Step 1 e a Task 7, Step 5 rodam a checagem e o build completo (testes + paper + tese).
- **Tese/paper quebrando no CI por caminho relativo** (`../../benchmarks/...`, `../bib/references`): coberto pelo job de papers com checkout completo (Task 4).
- **Dado sensível publicado ao tornar público**: auditoria de segredos já limpa; a Task 15, Step 1 repete a varredura imediatamente antes da mudança de visibilidade.

---

## Entrega E1 — CI que testa a biblioteca

Critério de aceite da entrega: um push no `master` dispara `CI` (testes gcc+clang com ASan/UBSan estritos e `-Werror`, memcheck com Valgrind) e `Papers` (SBC + tese), todos verdes; o workflow antigo some.

### Task 1: Sanitizers estritos e `EXTRA_CFLAGS` no Makefile

**Files:**
- Modify: `Makefile:4-6`

**Interfaces:**
- Produces: variável `EXTRA_CFLAGS` (vazia por padrão) anexada a `CFLAGS`; `TESTFLAGS` com `-fno-sanitize-recover=all`. Usadas pelo workflow da Task 3 (`make test CC=clang EXTRA_CFLAGS=-Werror`).

- [ ] **Step 1: Provar que hoje um erro de UBSan não falha o build**

Crie `/tmp/ubsan_probe.c`:

```c
#include <limits.h>
#include <stdio.h>
int main(void) {
    volatile int x = INT_MAX;
    x = x + 1; /* signed overflow: UB */
    printf("%d\n", x);
    return 0;
}
```

Run: `gcc -std=c99 -g -fsanitize=address -fsanitize=undefined -o /tmp/ubsan_probe /tmp/ubsan_probe.c && /tmp/ubsan_probe; echo "exit=$?"`
Expected: imprime `runtime error: signed integer overflow` **e** `exit=0` (este é o defeito).

- [ ] **Step 2: Editar `Makefile` linhas 4–6**

Substituir:

```make
CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2 -Iinclude -D_POSIX_C_SOURCE=200809L
TESTFLAGS = -g -fsanitize=address -fsanitize=undefined
```

por:

```make
CC = gcc
EXTRA_CFLAGS ?=
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2 -Iinclude -D_POSIX_C_SOURCE=200809L $(EXTRA_CFLAGS)
# -fno-sanitize-recover=all: any UBSan report aborts the test (non-zero exit)
TESTFLAGS = -g -fsanitize=address -fsanitize=undefined -fno-sanitize-recover=all
```

- [ ] **Step 3: Verificar o flag com o probe**

Run: `gcc -std=c99 -g -fsanitize=address -fsanitize=undefined -fno-sanitize-recover=all -o /tmp/ubsan_probe /tmp/ubsan_probe.c && /tmp/ubsan_probe; echo "exit=$?"`
Expected: `runtime error: signed integer overflow` e `exit=1`.

- [ ] **Step 4: Rodar a suíte completa com `-Werror`**

Run: `make clean && make test EXTRA_CFLAGS=-Werror; echo "exit=$?"`
Expected: `exit=0`, nenhuma linha `warning:` e nenhuma `runtime error` na saída (`make test EXTRA_CFLAGS=-Werror 2>&1 | grep -cE "warning:|runtime error"` → `0`).

- [ ] **Step 5: Commit**

```bash
git add Makefile
git commit -m "build(make): fail tests on any UBSan report and accept EXTRA_CFLAGS"
```

### Task 2: `make memcheck` funcional (Valgrind sem sanitizers, todas as suítes)

**Files:**
- Modify: `Makefile:449-460` (alvo `memcheck`) e a linha `.PHONY`

**Interfaces:**
- Consumes: `CFLAGS` da Task 1.
- Produces: alvo `memcheck` que compila cada suíte de `make test` sem sanitizers em `build/memcheck/` e falha (exit != 0) em qualquer erro de memória ou leak definido/indireto. Usado pelo job `memcheck` da Task 3.

- [ ] **Step 1: Confirmar o defeito atual**

Run: `make memcheck 2>&1 | tail -5; echo "exit=$?"`
Expected: falha/abort do Valgrind sobre binário com ASan (ex.: `ASan runtime does not come first` ou `Shadow memory range interleaves`), comprovando o defeito.

- [ ] **Step 2: Substituir o alvo `memcheck`**

Substituir o bloco inteiro (das linhas `# Memory leak check` até a última linha `valgrind ... test_valence`) por:

```make
# Memory leak check: Valgrind cannot run ASan binaries, so every suite from
# `make test` is rebuilt here WITHOUT sanitizers into build/memcheck/.
MEMCHECK_TESTS = test_main test_stereo test_i18n test_valence test_isotopes \
	test_sssr test_pagerank test_betweenness test_entropy test_substructure \
	test_degree_closeness test_graph_entropy test_clustering test_communities \
	test_shortest_paths test_hybridization test_cip_stereochemistry test_logp \
	test_flags test_ez_stereo test_boron test_rare_metals test_fast_parse \
	test_multifragment test_tpsa test_lipinski
VALGRIND = valgrind -q --leak-check=full --errors-for-leak-kinds=definite,indirect --error-exitcode=1

memcheck:
	@mkdir -p $(BUILD_DIR)/memcheck
	@set -e; for t in $(MEMCHECK_TESTS); do \
		echo "=== valgrind $$t ==="; \
		$(CC) $(CFLAGS) -O1 -g -o $(BUILD_DIR)/memcheck/$$t $(TEST_DIR)/$$t.c -lm; \
		$(VALGRIND) $(BUILD_DIR)/memcheck/$$t > $(BUILD_DIR)/memcheck/$$t.out; \
	done
	@echo "=== memcheck: all suites clean ==="
```

E acrescentar `memcheck` à linha `.PHONY: all test bench docs papers clean help` → `.PHONY: all test bench docs papers clean help memcheck coverage`.

- [ ] **Step 3: Rodar**

Run: `make memcheck; echo "exit=$?"`
Expected: 26 linhas `=== valgrind ... ===`, a linha final `=== memcheck: all suites clean ===` e `exit=0`. Se alguma suíte falhar, **pare**: é um bug real de memória — registre a suíte e a saída de `build/memcheck/<t>.out` e trate com systematic-debugging antes de seguir (não remova a suíte da lista).

- [ ] **Step 4: Provar que o alvo detecta leak**

Run:

```bash
printf '#include <stdlib.h>\nint main(void){ void* p = malloc(64); (void)p; return 0; }\n' > tests/unit/test_zz_leakprobe.c
make memcheck MEMCHECK_TESTS=test_zz_leakprobe; echo "exit=$?"
rm -f tests/unit/test_zz_leakprobe.c build/memcheck/test_zz_leakprobe*
```

Expected: relatório `definitely lost: 64 bytes` e `exit=2` (make propaga a falha).

- [ ] **Step 5: Commit**

```bash
git add Makefile
git commit -m "build(make): fix memcheck to run every suite under valgrind without sanitizers"
```

### Task 3: Workflow `CI` (testes gcc/clang + memcheck)

**Files:**
- Create: `.github/workflows/ci.yml` (substitui integralmente o atual)

**Interfaces:**
- Consumes: `make test CC=… EXTRA_CFLAGS=-Werror` (Task 1), `make memcheck` (Task 2).
- Produces: checks `test (gcc)`, `test (clang)`, `memcheck` — nomes usados na proteção de branch da Task 15.

- [ ] **Step 1: Escrever o workflow**

Conteúdo completo de `.github/workflows/ci.yml`:

```yaml
name: CI

on:
  push:
    branches: [master]
  pull_request:
    branches: [master]
  workflow_dispatch:

permissions:
  contents: read

concurrency:
  group: ci-${{ github.ref }}
  cancel-in-progress: true

jobs:
  test:
    name: test (${{ matrix.cc }})
    runs-on: ubuntu-24.04
    strategy:
      fail-fast: false
      matrix:
        cc: [gcc, clang]
    steps:
      - uses: actions/checkout@v4
      - name: Toolchain version
        run: ${{ matrix.cc }} --version
      - name: Unit tests (ASan + strict UBSan, -Werror)
        run: make test CC=${{ matrix.cc }} EXTRA_CFLAGS=-Werror

  memcheck:
    name: memcheck
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - name: Install valgrind
        run: sudo apt-get update && sudo apt-get install -y valgrind
      - name: Valgrind on every suite
        run: make memcheck
```

- [ ] **Step 2: Validar sintaxe YAML localmente**

Run: `python3 -c "import yaml,sys; d=yaml.safe_load(open('.github/workflows/ci.yml')); print(sorted(d['jobs']))"`
Expected: `['memcheck', 'test']`.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/ci.yml
git commit -m "ci: test the C library with gcc and clang (ASan/UBSan, -Werror) and valgrind"
```

- [ ] **Step 4: [CONFIRMAR] Push e acompanhamento**

Pedir confirmação ao mantenedor para `git push origin master` (o repo é privado; o push também publica os commits locais pendentes). Após o push:

Run: `gh run watch $(gh run list --workflow CI --limit 1 --json databaseId -q '.[0].databaseId') --exit-status; echo "exit=$?"`
Expected: os três jobs verdes, `exit=0`.

- [ ] **Step 5: Se `test (clang)` falhar por warning**

Run: `gh run view --log-failed | grep -E "warning:|error:" | sort | uniq -c`
Para cada warning: corrigir o código-fonte que o origina (nunca adicionar `-Wno-…` nem remover `-Werror`), rodar `make test` localmente com gcc para garantir que nada regrediu, commitar como `fix(<escopo>): silence clang -W<nome> in <arquivo>` e repetir o Step 4 até verde.

### Task 4: Workflow `Papers` (SBC + tese)

**Files:**
- Create: `.github/workflows/papers.yml`

**Interfaces:**
- Produces: artefatos `sbc_article-pdf` e `thesis-pdf` por execução.

- [ ] **Step 1: Escrever o workflow**

```yaml
name: Papers

on:
  push:
    branches: [master]
    paths:
      - "papers/**"
      - "benchmarks/results/**"
      - ".github/workflows/papers.yml"
  pull_request:
    branches: [master]
    paths:
      - "papers/**"
      - "benchmarks/results/**"
      - ".github/workflows/papers.yml"
  workflow_dispatch:

permissions:
  contents: read

jobs:
  latex:
    name: latex (${{ matrix.paper }})
    runs-on: ubuntu-24.04
    strategy:
      fail-fast: false
      matrix:
        paper: [sbc_article, thesis]
    steps:
      # Full checkout: the thesis inputs ../../benchmarks/results/plots/stats_table.tex
      # and the SBC article uses ../bib/references.bib.
      - uses: actions/checkout@v4
      - uses: xu-cheng/latex-action@v3
        with:
          root_file: main.tex
          working_directory: papers/${{ matrix.paper }}
      - uses: actions/upload-artifact@v4
        with:
          name: ${{ matrix.paper }}-pdf
          path: papers/${{ matrix.paper }}/main.pdf
```

- [ ] **Step 2: Validar YAML**

Run: `python3 -c "import yaml; d=yaml.safe_load(open('.github/workflows/papers.yml')); print(d['jobs']['latex']['strategy']['matrix'])"`
Expected: `{'paper': ['sbc_article', 'thesis']}`.

- [ ] **Step 3: Commit, [CONFIRMAR] push, acompanhar**

```bash
git add .github/workflows/papers.yml
git commit -m "ci(papers): build SBC article and thesis PDFs on master"
```

Após confirmação do push: `gh workflow run Papers && sleep 5 && gh run watch $(gh run list --workflow Papers --limit 1 --json databaseId -q '.[0].databaseId') --exit-status`
Expected: ambos os jobs verdes; `gh run download` dos artefatos traz dois PDFs (SBC com 12 páginas, tese com 111).

### Revisão E1

- [ ] Rodar o skill `code-review` sobre o diff de E1 (`git diff <base>..HEAD -- Makefile .github`) e resolver achados confirmados.
- [ ] Apresentar ao mantenedor: links das execuções verdes, tempo de cada job, e o que o CI agora cobre/não cobre. **Encerrar E1 só com o aceite dele.**

---

## Entrega E2 — Limpeza do repositório

Critério de aceite: nenhum binário, duplicata ou material de sessão de IA na árvore; `.gitignore` correto; nenhuma referência quebrada; `make test`, `make memcheck`, paper e tese continuam passando (CI verde).

Regra de decisão aplicada a cada item (registrada no commit): **remover** se for (a) artefato de build, (b) duplicata, (c) material de sessão/handoff de IA, (d) relatório superado por `benchmarks/CANONICAL_RESULTS.md`, ou (e) script avulso sem referência e superado; **mover** se for registro de decisão de engenharia com valor futuro; **manter** o resto.

### Task 5: Binários fora do versionamento e `.gitignore` corrigido

**Files:**
- Modify: `.gitignore`
- Untrack: `benchmarks/investigation/{analyze_failures,analyze_final_failures,analyze_remaining,sample_failures}`, `benchmarks/src/{benchmark_hybrid_full,benchmark_memory,benchmark_properties,benchmark_stdin_omp}`, `tests/vulkan/test_vme_bridge`

- [ ] **Step 1: Listar ELFs versionados (estado inicial)**

Run: `git ls-files -z | xargs -0 file | grep -c ELF`
Expected: `9`.

- [ ] **Step 2: Remover do índice (mantém os arquivos locais)**

```bash
git rm --cached benchmarks/investigation/analyze_failures benchmarks/investigation/analyze_final_failures \
  benchmarks/investigation/analyze_remaining benchmarks/investigation/sample_failures \
  benchmarks/src/benchmark_hybrid_full benchmarks/src/benchmark_memory \
  benchmarks/src/benchmark_properties benchmarks/src/benchmark_stdin_omp \
  tests/vulkan/test_vme_bridge
```

- [ ] **Step 3: Corrigir `.gitignore`**

1. Substituir as linhas 75–76:

```gitignore
benchmarks/datasets/results/ # Ignorar resultados gerados em datasets/results
benchmarks/datasets/results/* # Ignorar todos os arquivos dentro de datasets/results
```

por:

```gitignore
# Generated results inside datasets/
benchmarks/datasets/results/
```

2. Remover as duplicatas: a segunda ocorrência de `*.out` (linha 29, seção LaTeX) e a de `test_runner` (linha 55).
3. Remover a linha 39 `pnpm-lock.yaml` (o lockfile `docs/pnpm-lock.yaml` é versionado de propósito).
4. Acrescentar ao final:

```gitignore
# Benchmark executables built in place by benchmarks/src/Makefile
benchmarks/src/*
!benchmarks/src/*.c
!benchmarks/src/*.h
!benchmarks/src/Makefile
!benchmarks/src/*.md

# Vulkan test executables
tests/vulkan/test_*
!tests/vulkan/*.c

# Local tool state
.claude/
.superpowers/
```

- [ ] **Step 4: Verificar**

Run: `git ls-files -z | xargs -0 file | grep -c ELF; git check-ignore benchmarks/src/benchmark_hybrid_full tests/vulkan/test_vme_bridge; git check-ignore -q docs/pnpm-lock.yaml; echo "lock-ignored=$?"; git ls-files benchmarks/src | grep -vE '\.(c|h|md)$|Makefile$'`
Expected: `0` ELFs; os dois caminhos de binário impressos (ignorados); `lock-ignored=1` (o lockfile **não** é ignorado); a última listagem vazia.

- [ ] **Step 5: Commit**

```bash
git add .gitignore
git commit -m "chore(repo): untrack built executables and fix .gitignore rules"
```

### Task 6: Remover material sem valor e mover registros de engenharia

**Files:**
- Move: `docs/superpowers/specs/*` → `design/specs/`, `docs/superpowers/plans/*` → `design/plans/`, `archive/planning/GNN_BITNET_IMPLEMENTATION_PLAN.md` → `design/plans/2026-01-20-gnn-bitnet-implementation.md`
- Delete: `archive/` (restante), `agents/`, `GOVERNANCE.md`, `.gemini/`, `dr/`, `docs/archive/`, `benchmarks/archive/`, `benchmarks/investigation/`, `tests/debug/`, `benchmarks/CHEMBL_FAILURE_ANALYSIS.md`, `benchmarks/DOCUMENTATION_UPDATE_SUMMARY.md`, `benchmarks/PERFORMANCE_ANALYSIS.md`, `benchmarks/OPTIMIZATION_RESULTS.md`, `benchmarks/tools/{benchmark_chembl_fast,benchmark_chembl_simple,benchmark_chembl_optimized,analyze_chembl,analyze_failures,quick_coverage}.py`, `benchmarks/results/{chembl_10k_latest,chembl_10k_log,chembl_10k_optimized_log,parser_debug_report}.txt`, `benchmarks/datasets/chembl/chembl_34_smiles.txt.gz` (0 bytes), `benchmarks/datasets/benchmark_molecules.csv`
- Modify: `ROADMAP.md:37`, `TODO.md:35` (referências a `archive/`)
- Create: `design/README.md`

Nota sobre `dr/C SMILES Parser SLR & Hypergraph.md`: é uma revisão gerada por ferramenta de pesquisa automatizada, com citações não verificadas; publicá-la num repositório acadêmico é risco de integridade. Ela sai da árvore (permanece no histórico e pode ser recuperada com `git show <commit>:"dr/C SMILES Parser SLR & Hypergraph.md"`). Se o mantenedor quiser mantê-la como nota privada, copiar para fora do repo antes do Step 3.

- [ ] **Step 1: Checar referências de tudo que será removido**

Run:

```bash
for p in archive/ agents/ GOVERNANCE .gemini dr/ docs/archive benchmarks/archive benchmarks/investigation tests/debug \
  CHEMBL_FAILURE_ANALYSIS DOCUMENTATION_UPDATE_SUMMARY PERFORMANCE_ANALYSIS OPTIMIZATION_RESULTS \
  benchmark_chembl_fast benchmark_chembl_simple benchmark_chembl_optimized analyze_chembl analyze_failures.py quick_coverage \
  chembl_10k_log chembl_10k_optimized_log chembl_34_smiles benchmark_molecules.csv; do
  echo "$p -> $(git grep -l -F "$p" -- . ':!archive' ':!agents' ':!benchmarks/archive' ':!benchmarks/investigation' ':!docs/superpowers' ':!design' ':!GOVERNANCE.md' ':!benchmarks/CHEMBL_FAILURE_ANALYSIS.md' ':!benchmarks/DOCUMENTATION_UPDATE_SUMMARY.md' ':!benchmarks/PERFORMANCE_ANALYSIS.md' | tr '\n' ' ')"
done
```

Expected (estado auditado em 2026-10-11): apenas `archive/ -> ROADMAP.md TODO.md` e `.gitignore` para `tests/debug`; `chembl_10k` aparece no `Makefile` só como **saída** gerada (`chembl_10k_latest.csv`), não como entrada. Qualquer outra referência: corrigir no mesmo commit ou tirar o item da lista e anotar o motivo.

- [ ] **Step 2: Mover registros de engenharia**

```bash
mkdir -p design/specs design/plans
git mv docs/superpowers/specs/* design/specs/
git mv docs/superpowers/plans/* design/plans/
git mv archive/planning/GNN_BITNET_IMPLEMENTATION_PLAN.md design/plans/2026-01-20-gnn-bitnet-implementation.md
```

Criar `design/README.md`:

```markdown
# Design records

Engineering specs (`specs/`) and implementation plans (`plans/`) for libsml,
named `YYYY-MM-DD-<topic>`. They record why decisions were made; the code and
`benchmarks/CANONICAL_RESULTS.md` are the source of truth for what is current.
This directory is intentionally outside `docs/` so it is not published on the
documentation site.
```

- [ ] **Step 3: Remover**

```bash
git rm -r -q archive agents GOVERNANCE.md .gemini dr docs/archive benchmarks/archive benchmarks/investigation tests/debug \
  benchmarks/CHEMBL_FAILURE_ANALYSIS.md benchmarks/DOCUMENTATION_UPDATE_SUMMARY.md \
  benchmarks/PERFORMANCE_ANALYSIS.md benchmarks/OPTIMIZATION_RESULTS.md \
  benchmarks/tools/benchmark_chembl_fast.py benchmarks/tools/benchmark_chembl_simple.py \
  benchmarks/tools/benchmark_chembl_optimized.py benchmarks/tools/analyze_chembl.py \
  benchmarks/tools/analyze_failures.py benchmarks/tools/quick_coverage.py \
  benchmarks/results/chembl_10k_latest.txt benchmarks/results/chembl_10k_log.txt \
  benchmarks/results/chembl_10k_optimized_log.txt benchmarks/results/parser_debug_report.txt \
  benchmarks/datasets/chembl/chembl_34_smiles.txt.gz benchmarks/datasets/benchmark_molecules.csv
```

Remover as linhas `tests/debug/debug_*` e `!tests/debug/*.c` do `.gitignore`.

- [ ] **Step 4: Atualizar referências a `archive/`**

`ROADMAP.md:37` e `TODO.md:35`: trocar `archive/planning/GNN_BITNET_IMPLEMENTATION_PLAN.md` por `design/plans/2026-01-20-gnn-bitnet-implementation.md`.

- [ ] **Step 5: Verificar e commitar**

Run: `git grep -nE "archive/planning|docs/superpowers|benchmarks/investigation|GOVERNANCE\.md" -- . ':!design'; echo "dangling=$?"; make test >/dev/null && echo TEST-OK`
Expected: `dangling=1` (nenhuma ocorrência) e `TEST-OK`.

```bash
git add -A design ROADMAP.md TODO.md .gitignore
git commit -m "chore(repo): remove session artifacts and superseded reports; move design records to design/"
```

### Task 7: Deduplicar o Tox21

**Files:**
- Delete: `benchmarks/datasets/tox21_smiles.csv`, `benchmarks/datasets/tox21_stereochemistry.csv`
- Modify: `benchmarks/src/benchmark_stereochemistry.c:154`, `benchmarks/README.md:14-15,25,37,47,94-110`

- [ ] **Step 1: Confirmar que são o mesmo blob**

Run: `git ls-files -s benchmarks/datasets/tox21/tox21.csv benchmarks/datasets/tox21_smiles.csv benchmarks/datasets/tox21_stereochemistry.csv | awk '{print $2}' | sort -u | wc -l`
Expected: `1`. Se não for `1`, **pare** e não deduplique (os arquivos divergiram).

- [ ] **Step 2: Trocar o caminho no benchmark**

`benchmarks/src/benchmark_stereochemistry.c:154`:

```c
    run_benchmark("benchmarks/datasets/tox21/tox21.csv", &results);
```

- [ ] **Step 3: Atualizar `benchmarks/README.md`**

Na árvore de diretórios (linhas 14–15) trocar as duas entradas por `│   └── tox21/tox21.csv`; nas linhas 25, 37 e 47 trocar os caminhos por `datasets/tox21/tox21.csv`; na linha 47 substituir "(972 molecules with @/@@ centers)" por "(full Tox21; the benchmark counts the molecules with @/@@ centers)"; fundir as seções `### tox21_smiles.csv` e `### tox21_stereochemistry.csv` (linhas 94–110) numa única `### tox21/tox21.csv` com a descrição do dataset completo (7,831 molecules).

- [ ] **Step 4: Remover duplicatas, compilar o benchmark e commitar**

```bash
git rm -q benchmarks/datasets/tox21_smiles.csv benchmarks/datasets/tox21_stereochemistry.csv
git grep -n "tox21_smiles\|tox21_stereochemistry" -- . ':!design'; echo "dangling=$?"
gcc -std=c99 -O2 -Iinclude -D_POSIX_C_SOURCE=200809L -o /tmp/bstereo benchmarks/src/benchmark_stereochemistry.c -lm && /tmp/bstereo | tail -3
```

Expected: `dangling=1` e o benchmark roda lendo o arquivo canônico (sem erro de abertura). Não é medição de desempenho; só verificação de que funciona.

```bash
git add benchmarks
git commit -m "chore(datasets): deduplicate Tox21 into datasets/tox21/tox21.csv"
```

### Task 8: Limpeza local (não versionada)

**Files:** nenhum versionado.

- [ ] **Step 1: Inspecionar antes de apagar**

Run: `ls -la temp_runner.py user_message.txt coverage_arena.log papers/sbc_article/probe.* papers/sbc_article/main.log papers/sbc_article/main.pdf 2>&1; head -20 temp_runner.py user_message.txt`
Mostrar o conteúdo ao mantenedor.

- [ ] **Step 2: [CONFIRMAR] Apagar**

Com o aceite: `rm -f temp_runner.py user_message.txt coverage_arena.log papers/sbc_article/probe.* papers/sbc_article/main.log papers/sbc_article/main.pdf && make clean`
(`build/` e PDFs são regeneráveis; `venv/` fica.)

### Revisão E2

- [ ] CI verde após o push das Tasks 5–7 (**[CONFIRMAR]** push).
- [ ] `git ls-files | wc -l` antes/depois e a lista de diretórios removidos apresentados ao mantenedor. **Aceite dele encerra E2.**

---

## Entrega E3 — Comunidade, citação e versão

Critério de aceite: `community/profile` ≥ 85%; `Cite this repository` funcional (CITATION.cff válido); versão legível por máquina e coerente em header, CITATION e CHANGELOG; docs internas sem números superados.

### Task 9: Commitar as pendências do working tree

**Files:**
- Modify (já editados, só commitar): `LICENSE`, `README.md`
- Add: `benchmarks/results/canonical_2026-07-24/phaseA_summary.txt`

- [ ] **Step 1: Revisar o diff do README contra os números canônicos**

Run: `git diff README.md | grep -nE "[0-9]+([.,][0-9]+)?(M| ?×|x)" | head -40`
Cada número deve existir em `benchmarks/CANONICAL_RESULTS.md` ou em `phaseA_summary.txt`; anotar e corrigir qualquer divergência antes de commitar. Atenção especial: qualquer número de **percepção de anéis/SSSR** deve ser removido ou marcado como "pending re-measurement" (ver E4).

- [ ] **Step 2: Commits separados**

```bash
git add LICENSE && git commit -m "docs(license): name copyright holder and update years"
git add README.md && git commit -m "docs(readme): rewrite in English with canonical benchmark numbers"
git add -f benchmarks/results/canonical_2026-07-24/phaseA_summary.txt && git commit -m "bench(canonical): add Phase A summary backing the SBC paper numbers"
```

### Task 10: Macro de versão

**Files:**
- Modify: `include/smiles.h:1-8` (cabeçalho) e logo após os `#include` públicos
- Test: `tests/unit/test_main.c`

**Interfaces:**
- Produces: `SMILES_VERSION_MAJOR`, `SMILES_VERSION_MINOR`, `SMILES_VERSION_PATCH` (inteiros) e `SMILES_VERSION_STRING` (`"0.1.0"`). Usados por CITATION.cff (Task 11) e pelo release (Task 14).

- [ ] **Step 1: Teste que falha**

Em `tests/unit/test_main.c`, adicionar a função e chamá-la como primeira linha da `main()`:

```c
static void test_version_macros(void) {
    char buf[32];
    snprintf(buf, sizeof buf, "%d.%d.%d",
             SMILES_VERSION_MAJOR, SMILES_VERSION_MINOR, SMILES_VERSION_PATCH);
    assert(strcmp(buf, SMILES_VERSION_STRING) == 0);
    printf("  [OK] version macros (%s)\n", SMILES_VERSION_STRING);
}
```

(Garantir `#include <string.h>` no topo do arquivo.)

Run: `make test-main`
Expected: FAIL de compilação, `'SMILES_VERSION_MAJOR' undeclared`.

- [ ] **Step 2: Implementar**

Em `include/smiles.h`, trocar no comentário inicial `Author: Caio` por `Author: Caio Damasceno Alves` e manter `Version: 0.1.0`; logo após o bloco de `#include` da parte de declarações (fora do `#ifdef SMILES_IMPLEMENTATION`), inserir:

```c
/* Library version (Semantic Versioning 2.0.0). Keep in sync with
 * CITATION.cff and CHANGELOG.md. */
#define SMILES_VERSION_MAJOR 0
#define SMILES_VERSION_MINOR 1
#define SMILES_VERSION_PATCH 0
#define SMILES_VERSION_STRING "0.1.0"
```

- [ ] **Step 3: Verificar e commitar**

Run: `make test-main && make test >/dev/null && echo ALL-OK`
Expected: `[OK] version macros (0.1.0)` e `ALL-OK`.

```bash
git add include/smiles.h tests/unit/test_main.c
git commit -m "feat(core): expose SMILES_VERSION_* macros (0.1.0)"
```

### Task 11: CITATION.cff, CHANGELOG.md, .editorconfig, .mailmap

**Files:**
- Create: `CITATION.cff`, `CHANGELOG.md`, `.editorconfig`, `.mailmap`

- [ ] **Step 1: `CITATION.cff`**

```yaml
cff-version: 1.2.0
message: "If you use libsml in your research, please cite it using these metadata."
title: "libsml: a minimalist header-only C99 library for SMILES parsing"
type: software
authors:
  - family-names: "Damasceno Alves"
    given-names: "Caio"
    affiliation: "Independent Researcher"
license: MIT
version: "0.1.0"
repository-code: "https://github.com/CaioDamascenoAlves/libsml"
keywords:
  - SMILES
  - cheminformatics
  - parser
  - C99
  - header-only
  - CSR graph
```

(Sem `date-released` até o release da Task 14; sem `doi` até haver um. O mantenedor pode acrescentar `orcid` na revisão de E3.)

Run: `python3 -m pip install --quiet cffconvert 2>/dev/null; cffconvert --validate -i CITATION.cff; echo "exit=$?"`
Expected: `Citation metadata are valid according to schema version 1.2.0.` e `exit=0`. Se `pip` não puder instalar (rede), validar no GitHub após o push (a aba "Cite this repository" só aparece com arquivo válido).

- [ ] **Step 2: `CHANGELOG.md`**

```markdown
# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- `SMILES_VERSION_*` macros.
- Continuous integration: unit tests with gcc and clang under ASan/UBSan, Valgrind memcheck, and LaTeX builds of the papers.

### Fixed
- Test suites that printed failures but exited with status 0 now fail the build.
- `make memcheck` runs every suite under Valgrind (previously incompatible with ASan builds).
- Multi-fragment SMILES (`.` separator) are no longer truncated; Ga and Gd added to the element table.

### Known issues
- Ring perception returns a DFS fundamental cycle basis instead of a minimum cycle basis (SSSR); ring sizes of fused/bridged systems and rings larger than 32 atoms are wrong. A fix based on Relevant Cycles and Unique Ring Families is in progress.
- Aromaticity never removes aromaticity written in the input (e.g. `c1ccc1` stays aromatic).
```

- [ ] **Step 3: `.editorconfig`**

```ini
root = true

[*]
charset = utf-8
end_of_line = lf
insert_final_newline = true
trim_trailing_whitespace = true

[*.{c,h}]
indent_style = space
indent_size = 4

[Makefile]
indent_style = tab

[*.{yml,yaml,json,cff}]
indent_style = space
indent_size = 2

[*.md]
trim_trailing_whitespace = false
```

- [ ] **Step 4: `.mailmap`**

```
Caio Damasceno Alves <83442511+CaioDamascenoAlves@users.noreply.github.com> <caio.damasceno@aluno.ufop.edu.br>
Caio Damasceno Alves <83442511+CaioDamascenoAlves@users.noreply.github.com> <CaioDamascenoAlves>
Caio Damasceno Alves <83442511+CaioDamascenoAlves@users.noreply.github.com> Caio Damasceno <83442511+CaioDamascenoAlves@users.noreply.github.com>
```

Run: `git shortlog -sne | head`
Expected: uma única linha para `Caio Damasceno Alves <83442511+…noreply…>` (mais o bot do Copilot).

- [ ] **Step 5: [CONFIRMAR] identidade para commits futuros**

Propor ao mantenedor: `git config user.name "Caio Damasceno Alves" && git config user.email "83442511+CaioDamascenoAlves@users.noreply.github.com"` (config local do repo). Só aplicar com o aceite.

- [ ] **Step 6: Commit**

```bash
git add CITATION.cff CHANGELOG.md .editorconfig .mailmap
git commit -m "docs(repo): add CITATION.cff, CHANGELOG, .editorconfig and .mailmap"
```

### Task 12: SECURITY, CODE_OF_CONDUCT, CONTRIBUTING e templates

**Files:**
- Create: `SECURITY.md`, `CODE_OF_CONDUCT.md`, `.github/ISSUE_TEMPLATE/bug_report.yml`, `.github/ISSUE_TEMPLATE/feature_request.yml`, `.github/ISSUE_TEMPLATE/config.yml`, `.github/pull_request_template.md`
- Modify: `CONTRIBUTING.md` (reescrita em inglês)

- [ ] **Step 1: `SECURITY.md`**

```markdown
# Security Policy

libsml parses untrusted text (SMILES strings), so memory-safety bugs in the
parser are security bugs.

## Supported versions

Only the latest release receives fixes.

## Reporting a vulnerability

Please report vulnerabilities privately through GitHub's
"Report a vulnerability" button in the Security tab of this repository
(private vulnerability reporting). Do not open a public issue.

Include the SMILES input (or a file) that triggers the problem, the commit or
version, compiler and flags, and the sanitizer or Valgrind output if available.
You can expect an initial response within 7 days.
```

- [ ] **Step 2: `CODE_OF_CONDUCT.md`**

Baixar o texto oficial do Contributor Covenant 2.1:

Run: `curl -fsSL https://www.contributor-covenant.org/version/2/1/code_of_conduct/code_of_conduct.md -o CODE_OF_CONDUCT.md && grep -n "\[INSERT CONTACT METHOD\]" CODE_OF_CONDUCT.md`
Expected: uma ocorrência. Substituir `[INSERT CONTACT METHOD]` por `the maintainer through GitHub (@CaioDamascenoAlves)` — ou pelo contato que o mantenedor indicar na revisão de E3. Conferir que o arquivo não contém emojis.

- [ ] **Step 3: Templates de issue e PR**

`.github/ISSUE_TEMPLATE/bug_report.yml`:

```yaml
name: Bug report
description: A SMILES string is parsed incorrectly, rejected, or crashes the library
labels: [bug]
body:
  - type: input
    id: smiles
    attributes:
      label: SMILES input
      description: The exact string (or attach a file for many inputs)
    validations:
      required: true
  - type: textarea
    id: expected
    attributes:
      label: Expected behavior
    validations:
      required: true
  - type: textarea
    id: actual
    attributes:
      label: Actual behavior
      description: Output, error code, or sanitizer/Valgrind report
    validations:
      required: true
  - type: input
    id: version
    attributes:
      label: libsml version or commit
      description: Value of SMILES_VERSION_STRING or the commit hash
    validations:
      required: true
  - type: input
    id: env
    attributes:
      label: Compiler, flags and OS
```

`.github/ISSUE_TEMPLATE/feature_request.yml`:

```yaml
name: Feature request
description: Propose a capability for libsml
labels: [enhancement]
body:
  - type: textarea
    id: problem
    attributes:
      label: Problem
      description: What can you not do today?
    validations:
      required: true
  - type: textarea
    id: proposal
    attributes:
      label: Proposal
  - type: textarea
    id: references
    attributes:
      label: References
      description: OpenSMILES section, papers, or toolkit behavior to match
```

`.github/ISSUE_TEMPLATE/config.yml`:

```yaml
blank_issues_enabled: false
```

`.github/pull_request_template.md`:

```markdown
## Summary

## Checklist
- [ ] `make test` passes (ASan/UBSan)
- [ ] `make memcheck` passes
- [ ] Compiles without warnings (`-std=c99 -Wall -Wextra -pedantic`)
- [ ] New public functions have Doxygen comments (with complexity)
- [ ] CHANGELOG.md updated under [Unreleased]
```

- [ ] **Step 4: Reescrever `CONTRIBUTING.md` em inglês**

Ler o atual por completo e preservar suas regras técnicas, reorganizadas em: Getting started (`make test`, `make memcheck`), Code style (C99, 4 espaços, K&R, `smiles_` prefix, `CamelCase` types, `SCREAMING_SNAKE_CASE` constants, Doxygen obrigatório com complexidade), Tests (cada feature/bug com teste em `tests/unit/`, testes devem sair com status != 0 ao falhar), Commits (conventional commits com escopo, exemplos do CLAUDE.md), Pull requests (CI verde, CHANGELOG), Reporting bugs (templates, SECURITY.md para vulnerabilidades). Remover referências a `TODO.md` (ver Task 13).

- [ ] **Step 5: Validar YAML e commitar**

Run: `for f in .github/ISSUE_TEMPLATE/*.yml; do python3 -c "import yaml;yaml.safe_load(open('$f'))" && echo "$f ok"; done`
Expected: três `ok`.

```bash
git add SECURITY.md CODE_OF_CONDUCT.md CONTRIBUTING.md .github/ISSUE_TEMPLATE .github/pull_request_template.md
git commit -m "docs(community): add security policy, code of conduct, issue/PR templates; rewrite CONTRIBUTING"
```

### Task 13: ROADMAP como fonte única; CLAUDE.md atualizado

**Files:**
- Modify: `ROADMAP.md` (reescrita), `CLAUDE.md`, `docs/pt-BR/guide/limitacoes.md:83` (só se o link mudar)
- Delete: `TODO.md`

- [ ] **Step 1: Reescrever `ROADMAP.md` (inglês, sem emojis)**

Seções e conteúdo obrigatório:
- **Now:** correct ring perception (minimum cycle basis + Relevant Cycles + Unique Ring Families) — link `design/specs/` quando a spec de E4 existir; re-measure ring/full validation levels after the fix.
- **Next:** first public release `v0.1.0`; aromaticity model (do not trust input aromaticity blindly, e.g. `c1ccc1`); validation on 1B+ molecule datasets (ZINC20/Enamine).
- **Paused / future work:** GNN 1.58-bit inference (`design/plans/2026-01-20-gnn-bitnet-implementation.md`); VME GPU backend (decision: out of scope, see `benchmarks/CANONICAL_RESULTS.md`).
- **Done (high level):** CSR parser, valence, multi-fragment, modular headers (core + algorithms/properties/i18n), canonical benchmarks, CI.

- [ ] **Step 2: Remover `TODO.md` e corrigir referências**

Run: `git grep -n "TODO.md" -- . ':!design' ':!CHANGELOG.md'`
Expected (antes): `CLAUDE.md`, `CONTRIBUTING.md` (já reescrito), `README.md`. Trocar cada uma por `ROADMAP.md`. Depois: `git rm TODO.md`.

- [ ] **Step 3: Atualizar `CLAUDE.md`**

- Seção "Current Status": trocar "parse→CSR up to 5.3M mol/s (12 threads), 0.63M single-thread w/ valence default; 19–63× faster than RDKit" por "parse→CSR up to 5.04M mol/s (12 threads, syntactic), 0.63M single-thread with default valence validation; ~19× (syntactic) to ~59× (full) faster than RDKit; ~22× vs OpenBabel".
- Seção "Development Workflow → Test-Driven Development": passo 2 vira "Implement feature in `include/smiles.h` (or the relevant opt-in module header)".
- "Before Committing": trocar "Update TODO.md" por "Update ROADMAP.md / CHANGELOG.md".
- Documentar: specs/planos em `design/specs/` e `design/plans/`.

- [ ] **Step 4: Verificar e commitar**

Run: `git grep -nE "5\.3M|5\.33|63×|19–63|TODO\.md" -- . ':!design' ':!papers' ':!CHANGELOG.md'; echo "stale=$?"`
Expected: `stale=1`.

```bash
git add -A ROADMAP.md CLAUDE.md README.md docs TODO.md
git commit -m "docs(roadmap): make ROADMAP the single plan of record; refresh CLAUDE.md numbers"
```

### Revisão E3

- [ ] **[CONFIRMAR]** push; CI verde; `gh api repos/CaioDamascenoAlves/libsml/community/profile -q .health_percentage` ≥ 85.
- [ ] Mantenedor revisa CITATION (ORCID?), contato do Code of Conduct e o texto do CONTRIBUTING. **Aceite encerra E3.**

---

## Entrega E4 — Correção da percepção de anéis (pré-requisito, fora deste plano)

Executada pela spec `design/specs/<data>-ring-perception-urf-design.md` e seu plano próprio. Para E5 basta: `test_sssr_fused` no `make test`, auditoria ChEMBL com 0 divergências contra o oráculo, CHANGELOG "Known issues" atualizado, e números de SSSR/full re-medidos com a máquina ociosa (ou marcados "pending re-measurement" no README/CANONICAL_RESULTS).

---

## Entrega E5 — Release v0.1.0 e abertura pública

Critério de aceite: release `v0.1.0` com notas; repositório público com metadados, proteção de branch e relato privado de vulnerabilidades; PRs/branches abandonados encerrados. **Todos os passos desta entrega são [CONFIRMAR].**

### Task 14: Release v0.1.0

**Files:**
- Modify: `CHANGELOG.md`, `CITATION.cff`

- [ ] **Step 1: Fechar o CHANGELOG**

Renomear `## [Unreleased]` para `## [0.1.0] - <AAAA-MM-DD do dia>`, criar um `## [Unreleased]` vazio acima, mover "Known issues" já resolvidas por E4 para `### Fixed`, e acrescentar no fim:

```markdown
[Unreleased]: https://github.com/CaioDamascenoAlves/libsml/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/CaioDamascenoAlves/libsml/releases/tag/v0.1.0
```

- [ ] **Step 2: `CITATION.cff`** — acrescentar `date-released: "<AAAA-MM-DD>"`; validar com `cffconvert --validate`.

- [ ] **Step 3: Commit, tag anotada, push** **[CONFIRMAR]**

```bash
git add CHANGELOG.md CITATION.cff
git commit -m "chore(release): v0.1.0"
git tag -a v0.1.0 -m "libsml 0.1.0"
git push origin master v0.1.0
```

- [ ] **Step 4: GitHub Release** **[CONFIRMAR]**

Run: `awk '/^## \[0.1.0\]/{f=1;next} /^## \[/{f=0} f' CHANGELOG.md > /tmp/notes.md && gh release create v0.1.0 --title "libsml 0.1.0" --notes-file /tmp/notes.md --verify-tag`
Expected: URL do release. Anexar `include/smiles*.h` como assets: `gh release upload v0.1.0 include/smiles.h include/smiles_algorithms.h include/smiles_properties.h include/smiles_i18n.h`.

### Task 15: Metadados, higiene do GitHub e visibilidade

- [ ] **Step 1: Varredura final de segredos** — `git log --all --name-only --format= | sort -u | grep -iE "\.env|secret|token|credential|id_rsa|\.pem|\.key$"` e `git grep -nIE "(api[_-]?key|secret|token|password)\s*[:=]\s*['\"][^'\"]{8,}"`. Expected: nada. Se algo aparecer, **pare**.
- [ ] **Step 2: Metadados** **[CONFIRMAR]** — `gh repo edit --description "Minimalist header-only C99 SMILES parser: CSR molecular graphs, valence, rings, aromaticity" --add-topic smiles --add-topic cheminformatics --add-topic c99 --add-topic header-only --add-topic parser --add-topic molecular-graphs --enable-wiki=false --delete-branch-on-merge`
- [ ] **Step 3: PRs do Copilot** **[CONFIRMAR]** — `gh pr close 1 --delete-branch --comment "Closing: superseded by the repository cleanup and the English README."` e o mesmo para `2`.
- [ ] **Step 4: Visibilidade pública** **[CONFIRMAR — irreversível na prática: forks/clones podem existir a partir daqui]** — `gh repo edit --visibility public --accept-visibility-change-consequences`.
- [ ] **Step 5: Pós-público** **[CONFIRMAR]** — habilitar relato privado de vulnerabilidades: `gh api -X PUT repos/CaioDamascenoAlves/libsml/private-vulnerability-reporting`; proteção do `master` exigindo os checks `test (gcc)`, `test (clang)`, `memcheck`:

```bash
gh api -X PUT repos/CaioDamascenoAlves/libsml/branches/master/protection \
  -H "Accept: application/vnd.github+json" \
  -f "required_status_checks[strict]=true" \
  -f "required_status_checks[contexts][]=test (gcc)" \
  -f "required_status_checks[contexts][]=test (clang)" \
  -f "required_status_checks[contexts][]=memcheck" \
  -F "enforce_admins=false" -F "required_pull_request_reviews=null" -F "restrictions=null"
```

- [ ] **Step 6: Verificar** — `gh api repos/CaioDamascenoAlves/libsml/community/profile -q .health_percentage` (≥ 85), aba "Cite this repository" visível, release listado em `gh release list`.

### Task 16 (opcional, decidir na revisão de E5): Site de documentação no GitHub Pages

Só após o repo público. Em `docs/.vitepress/config.js` acrescentar `base: '/libsml/'`; criar `.github/workflows/docs.yml` com `actions/configure-pages@v5`, build `pnpm install --frozen-lockfile && pnpm docs:build` (conferir o nome do script em `docs/package.json`), `actions/upload-pages-artifact@v3` com `docs/.vitepress/dist` e `actions/deploy-pages@v4`; habilitar Pages com source "GitHub Actions". Escopo e conteúdo do site (há docs pt-BR/es com números antigos) devem ser revisados antes — candidato a plano próprio.

### Revisão E5

- [ ] Apresentar ao mantenedor: URL pública, release, saúde da comunidade, checks obrigatórios. **Encerramento do plano.**
