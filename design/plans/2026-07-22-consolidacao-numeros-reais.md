# Consolidação de Números Reais — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Medir todos os números de performance/AUC da libsml de forma reproduzível nesta máquina, estabelecer `benchmarks/CANONICAL_RESULTS.md` como fonte-da-verdade única, e propagá-la a todos os artefatos com rótulos honestos.

**Architecture:** Três tarefas de medição (escada de throughput, baseline RDKit, AUC do GNN) gravam logs em `benchmarks/results/canonical_2026-07-22/`. Uma tarefa consolida esses logs em `CANONICAL_RESULTS.md`. Quatro tarefas propagam para papers, README/docs, arquivos de status, e verificam.

**Tech Stack:** C99 (GCC), OpenMP, Vulkan (VME), Python 3 + RDKit 2025.09.3 (só como baseline externo) + PyTorch, LaTeX.

## Global Constraints

- Máquina de referência: **AMD Ryzen 5 5500U, 12 threads, AVX2**. Todo número é medido aqui, nesta sessão. Nenhum número é copiado sem re-medição (evidência antes de afirmação).
- RDKit é usado **estritamente como referência externa de comparação**, nunca no pipeline da libsml.
- Cada benchmark roda **3 vezes**; reporta-se a **mediana** e anota-se a variância.
- Diretório de logs desta rodada: `benchmarks/results/canonical_2026-07-22/`.
- Datasets canônicos: ChEMBL 2.85M = `benchmarks/datasets/chembl/chembl_smiles_only.txt`; Tox21 7.831 = `benchmarks/datasets/tox21/tox21.csv`.
- **Rótulo obrigatório** do número L1 (17,x M mol/s): "throughput de tokenização SWAR (sem validação, sem grafo)". Nunca aparece sem esse rótulo.
- Idioma: PT-BR nos textos/explicações, EN em código/comentários/commits.
- Se um número re-medido enfraquecer uma alegação, o texto se ajusta à realidade — não se preserva número antigo.

---

### Task 1: Medir a escada de throughput (L0–L4)

**Files:**
- Create: `benchmarks/results/canonical_2026-07-22/ladder_hybrid.log` (L0+L1)
- Create: `benchmarks/results/canonical_2026-07-22/ladder_valence.log` (L2+L3)
- Create: `benchmarks/results/canonical_2026-07-22/ladder_e2e.log` (L4)

**Interfaces:**
- Produces: valores brutos de throughput para L0 (scan), L1 (SWAR fused), L2 (parse→CSR), L3a/b/c (validação), L4 (E2E GNN), consumidos pela Task 4.

- [ ] **Step 1: Criar diretório de logs**

```bash
cd /home/caio/Desktop/libsml
mkdir -p benchmarks/results/canonical_2026-07-22
```

- [ ] **Step 2: Medir L0+L1 (scan + tokenização SWAR fused) — 3 rodadas**

O binário `benchmarks/src/benchmark_hybrid_full` já está compilado. Se faltar, recompilar com `cd benchmarks/src && make benchmark_hybrid_full`.

```bash
cd /home/caio/Desktop/libsml/benchmarks/src
for i in 1 2 3; do
  echo "=== run $i ===" 
  ./benchmark_hybrid_full ../datasets/chembl/chembl_smiles_only.txt
done 2>&1 | tee ../results/canonical_2026-07-22/ladder_hybrid.log
```

Expected: 3 blocos com linha `Scan: Found 2854815 molecules ... (~10X M/s)` (= L0) e `Throughput: ~17.X M mol/s` (= L1). Anotar a mediana das 3 rodadas.

- [ ] **Step 3: Medir L2+L3 (parse puro + níveis de validação) — 3 rodadas**

`benchmark_valence.c` reporta parsing puro e overhead de validação. Ele lê seu dataset internamente (Tox21). Verificar no topo de `tests/benchmarks/benchmark_valence.c` qual arquivo ele abre; se for caminho relativo a Tox21, garantir que roda a partir da raiz do repo.

```bash
cd /home/caio/Desktop/libsml
for i in 1 2 3; do echo "=== run $i ==="; make bench-valence; done 2>&1 | tee benchmarks/results/canonical_2026-07-22/ladder_valence.log
```

Expected: saída com throughput de "parsing puro" (= L2) e níveis "+Valência", "+SSSR", "Validação Completa" (= L3a/b/c) em mol/s. Anotar medianas.

- [ ] **Step 4: Medir L4 (E2E GNN Tox21) — 3 rodadas**

```bash
cd /home/caio/Desktop/libsml/gnn/tests
make bench_e2e_tox21
for i in 1 2 3; do echo "=== run $i ==="; ./bench_e2e_tox21; done 2>&1 | tee ../../benchmarks/results/canonical_2026-07-22/ladder_e2e.log
```

Expected: throughput de predições/s do pipeline SMILES→CSR→ternário→score. Anotar a mediana. Se o binário exigir argumento de dataset, checar `bench_e2e_tox21.c` e passar `../../benchmarks/datasets/chembl/chembl_smiles_only.txt`.

- [ ] **Step 5: Registrar as medianas num resumo legível**

Criar `benchmarks/results/canonical_2026-07-22/ladder_summary.txt` com uma linha por nível: `NIVEL | valor_mediano_mol_s | variancia | dataset | comando`. Preencher com os valores reais capturados nos 3 logs.

- [ ] **Step 6: Commit**

```bash
cd /home/caio/Desktop/libsml
git add benchmarks/results/canonical_2026-07-22/
git commit -m "bench(canonical): measure libsml throughput ladder L0-L4 on Ryzen 5 5500U"
```

---

### Task 2: Baseline RDKit canônico no Tox21

**Files:**
- Create: `benchmarks/rdkit_baseline.py`
- Create: `benchmarks/results/canonical_2026-07-22/rdkit_baseline.log`

**Interfaces:**
- Consumes: dataset `benchmarks/datasets/tox21/tox21.csv`.
- Produces: dois números (RDKit `sanitize=False` mol/s, RDKit `sanitize=True` mol/s) no Tox21 7.831, consumidos pela Task 4.

- [ ] **Step 1: Escrever o script de baseline**

```python
#!/usr/bin/env python3
"""Canonical RDKit parsing baseline for libsml comparison.

Measures Chem.MolFromSmiles throughput (sanitize=False / sanitize=True)
on the Tox21 dataset. RDKit is used ONLY as an external reference baseline,
never in the libsml pipeline.

Usage: python3 rdkit_baseline.py
"""
import csv
import statistics
import time
import rdkit
from rdkit import Chem, RDLogger

RDLogger.DisableLog("rdApp.*")

DATASET = "datasets/tox21/tox21.csv"
RUNS = 3


def load_smiles(path):
    smiles = []
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        col = "smiles" if "smiles" in reader.fieldnames else "SMILES"
        for row in reader:
            s = row.get(col)
            if s:
                smiles.append(s)
    return smiles


def bench(smiles, sanitize):
    # warm-up
    for s in smiles[:100]:
        Chem.MolFromSmiles(s, sanitize=sanitize)
    rates = []
    for _ in range(RUNS):
        t0 = time.perf_counter()
        for s in smiles:
            Chem.MolFromSmiles(s, sanitize=sanitize)
        dt = time.perf_counter() - t0
        rates.append(len(smiles) / dt)
    return statistics.median(rates), rates


def main():
    smiles = load_smiles(DATASET)
    print(f"RDKit {rdkit.__version__} | dataset {DATASET} | n={len(smiles)}")
    for sanitize in (False, True):
        med, rates = bench(smiles, sanitize)
        print(f"sanitize={sanitize}: median={med:,.0f} mol/s  runs={[round(r) for r in rates]}")


if __name__ == "__main__":
    main()
```

- [ ] **Step 2: Rodar e capturar**

```bash
cd /home/caio/Desktop/libsml/benchmarks
python3 rdkit_baseline.py 2>&1 | tee results/canonical_2026-07-22/rdkit_baseline.log
```

Expected: linha com versão do RDKit e `n=7831` (ou contagem real do CSV), seguida de duas linhas `sanitize=False: median=... mol/s` e `sanitize=True: median=... mol/s`. Anotar os dois valores medianos.

- [ ] **Step 3: Commit**

```bash
cd /home/caio/Desktop/libsml
git add benchmarks/rdkit_baseline.py benchmarks/results/canonical_2026-07-22/rdkit_baseline.log
git commit -m "bench(canonical): add reproducible RDKit baseline on Tox21 (sanitize on/off)"
```

---

### Task 3: AUC do GNN nos 12 endpoints do Tox21

**Files:**
- Modify (se necessário): `gnn/training/extract_features` (recompilar a partir de `extract_features.c`)
- Create: `benchmarks/results/canonical_2026-07-22/gnn_12endpoints.log`

**Interfaces:**
- Consumes: `gnn/training/train_all_endpoints.py` (já existe; loop nos 12 endpoints, SEED=42, TRAIN_SPLIT=0.8, features via extractor libsml).
- Produces: AUC por endpoint + macro-AUC média dos 12, consumidos pela Task 4.

- [ ] **Step 1: Garantir o extractor compilado**

```bash
cd /home/caio/Desktop/libsml/gnn/training
test -x extract_features || cc -O2 -I../../include -o extract_features extract_features.c -lm
```

Expected: binário `extract_features` presente e executável.

- [ ] **Step 2: Rodar o treino dos 12 endpoints e capturar**

```bash
cd /home/caio/Desktop/libsml/gnn/training
python3 train_all_endpoints.py 2>&1 | tee ../../benchmarks/results/canonical_2026-07-22/gnn_12endpoints.log
```

Expected: uma linha de AUC por endpoint (NR-AR, NR-AR-LBD, NR-AhR, NR-Aromatase, NR-ER, NR-ER-LBD, NR-PPAR-gamma, SR-ARE, SR-ATAD5, SR-HSE, SR-MMP, SR-p53) e, se o script imprimir, a média. Se o script NÃO imprimir a média macro, calcular manualmente a média aritmética das 12 AUCs e anotar.

- [ ] **Step 3: Registrar a tabela por endpoint + macro-AUC**

Criar `benchmarks/results/canonical_2026-07-22/gnn_summary.txt` com: uma linha por endpoint (`endpoint | AUC`), a linha `MACRO_AUC | media`, e destacar melhor/pior endpoint. Preencher com os valores reais do log.

- [ ] **Step 4: Commit**

```bash
cd /home/caio/Desktop/libsml
git add benchmarks/results/canonical_2026-07-22/gnn_12endpoints.log benchmarks/results/canonical_2026-07-22/gnn_summary.txt
git commit -m "bench(canonical): measure GNN macro-AUC over 12 Tox21 endpoints"
```

---

### Task 4: Escrever `CANONICAL_RESULTS.md` (fonte-da-verdade)

**Files:**
- Create: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Consumes: `benchmarks/results/canonical_2026-07-22/{ladder_summary.txt, rdkit_baseline.log, gnn_summary.txt}`.
- Produces: o documento canônico com todos os valores + rótulos + comandos de reprodução, consumido pelas Tasks 5–7.

- [ ] **Step 1: Escrever o documento com os valores reais medidos**

O documento DEVE conter, com valores preenchidos a partir dos logs das Tasks 1–3 (não deixar nenhum placeholder):

1. Cabeçalho: máquina (Ryzen 5 5500U), data (2026-07-22), versões (GCC, RDKit 2025.09.3), datasets.
2. **Escada de throughput** (tabela): Nível | O que mede (rótulo exato) | Valor mediano (mol/s) | Variância | Dataset | Comando de reprodução. Linhas L0, L1 (com o rótulo obrigatório), L2, L3a/b/c, L4.
3. **Baseline RDKit** (tabela): sanitize=False, sanitize=True, valores, n, comando.
4. **Speedups canônicos** (exatamente dois, cada um mostrando a conta):
   - Parse sintático = L2 ÷ RDKit(sanitize=False).
   - Pipeline completo = L3-completa ÷ RDKit(sanitize=True).
5. **AUC GNN** (tabela): 12 endpoints + linha macro-AUC média; NR-AhR marcado como "melhor endpoint".
6. Nota final: "Qualquer alegação numérica em papers/docs/README deriva deste arquivo."

- [ ] **Step 2: Auto-verificar ausência de placeholders**

```bash
cd /home/caio/Desktop/libsml
grep -niE "TBD|TODO|XXX|\bX\.X\b|preencher|\.\.\." benchmarks/CANONICAL_RESULTS.md || echo "OK: sem placeholders"
```

Expected: `OK: sem placeholders`.

- [ ] **Step 3: Commit**

```bash
cd /home/caio/Desktop/libsml
git add benchmarks/CANONICAL_RESULTS.md
git commit -m "docs(canonical): establish CANONICAL_RESULTS.md as single source of truth"
```

---

### Task 5: Propagar para os papers (tese + SBC)

**Files:**
- Modify: `papers/thesis/main.tex` (resumo linha ~110, contribuições ~139, tabelas ~508 e ~544, conclusões ~554/~563/~585)
- Modify: `papers/thesis/chapters/algorithms_catalog.tex` (~783), `experimental_results.tex`, `methodology_datasets.tex`
- Modify: `papers/sbc_article/main.tex` (resumo ~24/~28, tabela ~53, ~70, conclusões ~119), `papers/sbc_article/related_work.tex`

**Interfaces:**
- Consumes: `benchmarks/CANONICAL_RESULTS.md` (todos os valores e rótulos vêm dele).

- [ ] **Step 1: Reconciliar o resumo e a tabela da tese**

Substituir na tese os números conflitantes pela fonte canônica. Regras concretas:
- O resumo (`main.tex:110`) e as contribuições (`:139`) NÃO podem citar um speedup diferente da tabela. Usar o speedup canônico de **parse sintático** (L2 ÷ RDKit sanitize=False) e citar o throughput L2 real.
- A tabela `tab:parsing_pure` (~508) usa L2 e RDKit(sanitize=False) canônicos.
- A tabela `tab:with_validation` (~544) usa L2 (nível 1) e L3a/b/c canônicos.
- A frase de "66×" (~554) usa o speedup canônico de **pipeline completo** (L3-completa ÷ RDKit sanitize=True).
- Remover a alegação "123×" se ela não corresponder a nenhum dos dois speedups canônicos.

- [ ] **Step 2: Reconciliar o SBC**

- O resumo (~24/~28) e a tabela "Evolução do Throughput" (~53): manter o headline L1 (17,x M) **com o rótulo obrigatório** ("tokenização SWAR, sem validação, sem grafo") e adicionar/citar o L2 (parse completo) ao lado, para o leitor ver a escada. O speedup 69,6× deve derivar do baseline scalar realmente medido; se o "Scalar Baseline 248.244" e "GPU Híbrido 1.915.256" não tiverem correspondência reproduzível em `CANONICAL_RESULTS.md`, remover essas linhas órfãs e reconstruir a tabela só com níveis medidos.
- A frase "300× mais eficiente" (~70): substituir pelo speedup canônico rotulado, ou remover se não derivável.

- [ ] **Step 3: Compilar os papers**

```bash
cd /home/caio/Desktop/libsml
make papers 2>&1 | tail -20
```

Expected: PDFs gerados sem erro de compilação LaTeX. Se `make papers` falhar por ambiente, compilar individualmente (`make papers-thesis`, `make papers-sbc`) e reportar o erro.

- [ ] **Step 4: Commit**

```bash
cd /home/caio/Desktop/libsml
git add papers/
git commit -m "paper: reconcile all performance numbers with CANONICAL_RESULTS.md"
```

---

### Task 6: Propagar para README e docs (en/es/pt-BR)

**Files:**
- Modify: `README.md` (linhas ~34, ~57–66, ~122–126, ~268–283)
- Modify: `docs/index.md` (~10–27), `docs/benchmarks/performance.md` (~18–42), `docs/guide/gpu-acceleration.md` (~11–20), `docs/architecture/state-of-the-art.md` (~259), `docs/guide/molecular-properties.md` (~401–409)
- Modify: `docs/pt-BR/index.md` (~48–50), `docs/pt-BR/guide/limitacoes.md` (~39)
- Modify: `docs/es/index.md` (~48–50)

**Interfaces:**
- Consumes: `benchmarks/CANONICAL_RESULTS.md`.

- [ ] **Step 1: Atualizar README com a escada canônica**

Substituir as tabelas de throughput do README pelos níveis L0–L4 canônicos com rótulos. Onde houver "17M+ mol/s" solto (ex.: ~34), acrescentar o rótulo de tokenização e citar o L2 ao lado. Atualizar a tabela de comparação vs RDKit (~57) para os dois speedups canônicos.

- [ ] **Step 2: Atualizar docs em inglês**

Em `docs/index.md`, `docs/benchmarks/performance.md`, `docs/guide/gpu-acceleration.md`, `docs/architecture/state-of-the-art.md`: substituir as tabelas de throughput (1.91M / 17.28M / 248k etc.) pelos valores canônicos rotulados. Onde o "GPU Hybrid 1.91M" não tiver correspondência em `CANONICAL_RESULTS.md`, remover a linha.

- [ ] **Step 3: Atualizar docs pt-BR e es**

Em `docs/pt-BR/index.md` e `docs/es/index.md`, a tabela usa RDKit 11.003 / 64.890 e libsml 1.358.892 (123×). Substituir pelos números canônicos (L2 e RDKit medidos) e pelo speedup canônico de parse sintático, mantendo a tradução coerente com a versão em inglês.

- [ ] **Step 4: Verificar consistência entre idiomas**

```bash
cd /home/caio/Desktop/libsml
grep -rniE "123|1\.358|1\.915|64\.890|11\.003" docs/ README.md || echo "OK: nenhum orfao nos docs/README"
```

Expected: `OK: nenhum orfao nos docs/README` (ou apenas ocorrências já rotuladas e reconciliadas — inspecionar cada acerto).

- [ ] **Step 5: Commit**

```bash
cd /home/caio/Desktop/libsml
git add README.md docs/
git commit -m "docs: align README and all-language docs with CANONICAL_RESULTS.md"
```

---

### Task 7: Propagar para CLAUDE.md, TODO.md, ROADMAP.md

**Files:**
- Modify: `CLAUDE.md` (~31, ~150–152), `TODO.md` (~4, ~24–48), `ROADMAP.md` (~13–57)

**Interfaces:**
- Consumes: `benchmarks/CANONICAL_RESULTS.md`.

- [ ] **Step 1: Corrigir CLAUDE.md**

Na seção "Current Status": o "World Record 17.28M" recebe o rótulo canônico (tokenização SWAR, sem validação) e o L2 real ao lado. O comentário "(Record: 1.91M mol/s)" (~31) é corrigido/removido conforme `CANONICAL_RESULTS.md`.

- [ ] **Step 2: Corrigir TODO.md e ROADMAP.md**

Ajustar os throughputs citados (17.28M, 100M scan, 3.32M, 7.79M, 1.47M) para os valores canônicos rotulados. Onde um número não tiver correspondência reproduzível, marcá-lo como estimativa antiga ou removê-lo.

- [ ] **Step 3: Commit**

```bash
cd /home/caio/Desktop/libsml
git add CLAUDE.md TODO.md ROADMAP.md
git commit -m "docs: reconcile status files (CLAUDE/TODO/ROADMAP) with canonical numbers"
```

---

### Task 8: Verificação final

**Files:**
- Nenhum novo; verificação global.

- [ ] **Step 1: Grep global por números órfãos**

```bash
cd /home/caio/Desktop/libsml
grep -rniE "1\.358\.892|1\.358M|1915256|1\.915\.256|248\.244|64\.890|11\.003|123×|123x|300×|300x|69\.6|14\.4" \
  --include="*.md" --include="*.tex" . | grep -viE "/venv/|/archive/|/build/|CANONICAL_RESULTS|superpowers/(specs|plans)"
```

Expected: nenhuma linha (ou apenas ocorrências deliberadamente mantidas e rotuladas — justificar cada uma). Corrigir qualquer sobra.

- [ ] **Step 2: Recompilar papers e confirmar**

```bash
cd /home/caio/Desktop/libsml
make papers 2>&1 | tail -10
```

Expected: compila sem erro.

- [ ] **Step 3: Conferência cruzada final**

Abrir `benchmarks/CANONICAL_RESULTS.md` e confirmar, artefato por artefato (papers, README, docs, status), que cada número citado bate em valor e rótulo com a fonte-da-verdade. Registrar a conferência.

- [ ] **Step 4: Commit final**

```bash
cd /home/caio/Desktop/libsml
git add -A
git commit -m "chore: verify all artifacts consistent with CANONICAL_RESULTS.md"
```

---

## Notas de execução

- As Tasks 1–3 (medição) são **independentes entre si** e podem rodar em paralelo; as Tasks 4–8 são **sequenciais** e dependem das medições.
- Se qualquer medição divergir muito dos números antigos, isso é esperado — a realidade medida prevalece. Anotar a divergência no commit.
