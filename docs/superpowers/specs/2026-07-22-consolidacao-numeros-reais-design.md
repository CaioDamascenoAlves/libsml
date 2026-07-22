# Consolidação de Números Reais — libsml

**Data:** 2026-07-22
**Autor:** Caio Damasceno Alves (com Claude Code)
**Tipo:** Auditoria de integridade de dados / reconciliação de benchmarks
**Máquina de referência:** AMD Ryzen 5 5500U (12 threads, AVX2), Linux 6.12

## 1. Problema

Os números de performance da libsml estão inconsistentes e, em alguns casos,
comparam grandezas diferentes vendendo-as como "o número". Exemplos concretos
já identificados:

- **Contradição intra-documento (tese):** o resumo afirma "1.358M mol/s, 123×
  mais rápido que RDKit"; a tabela `tab:parsing_pure` da mesma tese afirma
  "1.681.281 mol/s, 14.4×" (contra RDKit `sanitize=False` = 116.875). Os 123×
  derivam de um RDKit sanitizado (~11k mol/s) citado em outro lugar. São
  comparações maçã-com-laranja no mesmo texto.
- **Contradição entre papers:** o artigo SBC usa headline de 17,28M mol/s
  (69,6×), enquanto a tese usa 1,358M mol/s (123×). O 17,28M mede apenas
  tokenização SWAR *fused* (sem validação, sem construção de grafo CSR),
  confirmado por leitura de `benchmarks/src/benchmark_hybrid_full.c` e
  reprodução (17,61M mol/s nesta máquina em 2026-07-22).
- **Multiplicadores vs RDKit descontrolados** espalhados pelo repositório:
  123×, 66×, 300×, 114×, 69,6×, 14,4× — sem baseline único.
- **Números órfãos** cuja proveniência não é reproduzível: 1.915.256 (GPU
  Híbrido), 64.890 / 11.003 (RDKit nos docs), 248.244 (scalar baseline SBC).
- **AUC do GNN:** 0.898 é do endpoint NR-AhR isolado, mas aparece como se fosse
  o número global do Tox21. O SOTA de 12 tarefas é ~0.83–0.85 (não comparável
  a um único endpoint).

O 17,28M mol/s **é real** — mas mede o fast-path de tokenização sem validação.
O objetivo deste trabalho é fechar todas essas lacunas: medir tudo de forma
reproduzível nesta máquina, estabelecer uma fonte-da-verdade única e propagá-la
a todos os artefatos, com rótulos honestos.

**Fora de escopo (YAGNI):** melhorar performance, avançar features, alterar a
arquitetura do modelo GNN além do re-treino necessário para medir a AUC.

## 2. Objetivo

Deixar o repositório "redondo": código, docs e papers citando **apenas** números
reais, medidos nesta máquina, cada um com metodologia, dataset e comando de
reprodução anexados, e com rótulos que deixam claro exatamente o que cada número
mede.

## 3. Componentes

### 3.1 Escada de medição canônica (rodada única, documentada)

Todas as medições no Ryzen 5 5500U. Cada nível mede um estágio distinto do
pipeline e é rotulado como tal — nunca apresentado como "o número" isolado.

| Nível | Mede | Fonte / comando | Dataset |
|---|---|---|---|
| L0 | Scan SIMD de fronteiras de moléculas | fase de scan do `benchmark_hybrid_full` | ChEMBL 2.85M |
| L1 | Tokenização SWAR *fused* (sem validação, sem grafo CSR), 4 threads + dispatch GPU async | `benchmark_hybrid_full` | ChEMBL 2.85M |
| L2 | Parse completo → grafo CSR (`smiles_parse`), single-thread | `benchmark_valence` nível 1 (parsing puro) | Tox21 7.831 |
| L3 | Parse + validação: (a) valência, (b) +SSSR, (c) completa | `benchmark_valence` níveis 2–4 | Tox21 7.831 |
| L4 | E2E GNN Tox21 (SMILES→CSR→ternário→score) | `gnn/tests/bench_e2e_tox21` | ChEMBL 2.85M |

Observações de metodologia:
- L1 é o "17,28M". Rótulo canônico: **"throughput de tokenização SWAR (sem
  validação, sem grafo)"**. Nunca aparece sem esse rótulo.
- L2 é o número de "parse real" — a base honesta para comparação sintática vs
  RDKit.
- Se um "modo" citado hoje (ex.: "GPU Híbrido 1,91M") não corresponder a nenhum
  benchmark reproduzível existente, ele é **removido** dos artefatos, não
  mantido como número órfão.

### 3.2 Baseline RDKit canônico

- Ferramenta: RDKit **2025.09.3** (já instalado no sistema; `python3 -c "import
  rdkit"`). Usado **estritamente como referência externa de comparação**, nunca
  no pipeline da libsml.
- Dataset: **Tox21 pequeno** (`benchmarks/datasets/tox21/tox21.csv`, 7.831
  moléculas) — escolhido porque o RDKit sanitizado é lento e o Tox21 dá uma
  comparação rápida e justa contra a L2/L3 medidas no mesmo dataset.
- Medições: `Chem.MolFromSmiles` com `sanitize=False` e `sanitize=True`,
  cronometradas em Python puro (sem I/O de disco no loop cronometrado),
  reportando mol/s.
- Script novo: `benchmarks/rdkit_baseline.py` (isolado; documenta versão do
  RDKit, dataset, contagem, e os dois números).

### 3.3 Speedups derivados e honestos

Toda alegação "N×" deriva de **duas comparações rotuladas**, jamais misturadas:

1. **Parse sintático:** libsml L2 (parse→CSR, single-thread) ÷ RDKit
   `sanitize=False`, ambos no Tox21 7.831.
2. **Pipeline completo:** libsml L3-completa ÷ RDKit `sanitize=True`, ambos no
   Tox21 7.831.

Estes dois números substituem os 123× / 66× / 300× / 14,4× espalhados. Cada
tabela indica qual das duas comparações está usando.

### 3.4 Números de GNN/AUC

- Re-treino dos 12 endpoints do Tox21 usando o pipeline existente
  (`gnn/training/extract_features.c` + `train_all_endpoints.py` /
  `train_multitask.py`), com features extraídas pela libsml (sem RDKit).
- Reportar: **macro-AUC média dos 12 endpoints** (número comparável ao SOTA
  ~0.83–0.85) + **tabela completa por endpoint**. NR-AhR 0.898 rotulado como
  "melhor endpoint", nunca como número global.
- Registrar a divisão (split) usada e a semente, para reprodutibilidade.

### 3.5 Fonte-da-verdade e propagação

- **Entregável central:** `benchmarks/CANONICAL_RESULTS.md`. Para cada número:
  valor, metodologia exata, dataset, máquina, data, e comando de reprodução.
  Contém a escada L0–L4, o baseline RDKit, os dois speedups, e a tabela de AUC.
- **Propagação** para todos os artefatos, cada um citando apenas números do
  `CANONICAL_RESULTS.md` com rótulos consistentes:
  - `papers/thesis/main.tex` + `papers/thesis/chapters/*.tex`
  - `papers/sbc_article/main.tex` + `related_work.tex`
  - `README.md`
  - `docs/index.md`, `docs/benchmarks/*.md`, `docs/guide/*.md`,
    `docs/architecture/*.md`
  - `docs/pt-BR/*`, `docs/es/*` (tabelas equivalentes)
  - `CLAUDE.md`, `TODO.md`, `ROADMAP.md`

### 3.6 Verificação final

- `grep` no repositório pelos números órfãos antigos (`1.358`, `1.915.256`,
  `1915256`, `248.244`, `64.890`, `11.003`, `123×`/`123x`, `300×`/`300x`,
  `69.6`, `14.4×`) para garantir que nenhum sobreviveu sem rótulo ou sem
  corresponder ao `CANONICAL_RESULTS.md`.
- Recompilar os papers (`make papers`) para confirmar que compilam após as
  edições.
- Toda medição deve ter sido efetivamente executada nesta sessão — nenhum
  número é copiado sem re-medição (regra de "evidência antes de afirmação").

## 4. Critérios de sucesso

1. `benchmarks/CANONICAL_RESULTS.md` existe, com todos os números medidos nesta
   máquina nesta data, cada um reproduzível pelo comando anexado.
2. Nenhuma contradição intra ou entre documentos: um dado número aparece com o
   mesmo valor e o mesmo rótulo em todos os artefatos.
3. O 17,28M (L1) sempre aparece rotulado como tokenização sem validação, ao lado
   do número de parse completo (L2).
4. Os speedups vs RDKit derivam das duas comparações canônicas medidas no Tox21.
5. A AUC do GNN é reportada como macro-média dos 12 endpoints + tabela por
   endpoint; NR-AhR nunca é o número global.
6. Papers compilam (`make papers`); `grep` de verificação não acha órfãos.

## 5. Riscos e mitigação

- **Re-medição diverge dos números atuais:** esperado e desejado — a fonte-da-
  verdade é a medição de hoje, não os textos antigos. Se um número novo
  enfraquecer uma alegação, o texto é ajustado para a realidade (o ponto do
  trabalho é honestidade, não preservar números).
- **Variância de timing:** rodar cada benchmark algumas vezes e reportar a
  mediana; anotar a variância observada.
- **Modo citado sem benchmark reproduzível:** remover do texto em vez de manter
  como órfão.

## 6. Ordem de execução (alto nível)

1. Medir a escada L0–L4 e registrar valores brutos.
2. Escrever e rodar `rdkit_baseline.py`; registrar os dois números.
3. Re-treinar os 12 endpoints; registrar macro-AUC + tabela.
4. Consolidar tudo em `benchmarks/CANONICAL_RESULTS.md` com proveniência.
5. Propagar para papers, README, docs (en/es/pt-BR), CLAUDE/TODO/ROADMAP.
6. Verificar (grep de órfãos + `make papers`).
