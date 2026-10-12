# Fortalecimento do artigo SBC: de artefato a grau de pesquisa

**Data:** 2026-07-24
**Autor:** Caio Damasceno Alves (com Claude Code)
**Tipo:** Coleta de dados experimentais + revisão de artigo acadêmico

## 1. Problema

A análise crítica do artigo SBC (`papers/sbc_article/`) identificou que ele é um
*paper* de engenharia/artefato honesto, mas com fragilidades de pesquisa:
1. **Corretude nunca demonstrada** --- "100% de sucesso" significa parseado sem
   erro, não que o grafo esteja correto. Não há comparação de saída com o RDKit.
2. **Comparação descasada** --- os *speedups* (19--63x) vêm do Tox21 (7.831 mol,
   single-thread); a escala (5,33M/s) vem do ChEMBL (2,85M, 12 threads). Um único
   competidor (RDKit); OpenBabel citado mas não medido.
3. **VME descrito mas não avaliado** --- ocupa *abstract* + subseção sem um único
   número de GPU.
4. **Tese "Data-Oriented Design → velocidade" não comprovada** --- sem contadores
   de hardware (cache-miss, IPC).
5. **Footprint é conta de guardanapo** (76 bytes de um benzeno), não medição.
6. **Related work grande demais e parcialmente tangencial** (hipergrafos etc.).
7. Sem declaração de disponibilidade do artefato; ênfase de números desequilibrada.

## 2. Objetivo

Coletar os dados experimentais faltantes e revisar o artigo para que as alegações
sejam sustentadas por evidência, elevando-o de "artefato" a "pesquisa defensável",
sem inflar nem inventar nada. Todos os números novos entram no
`benchmarks/CANONICAL_RESULTS.md` (fonte-da-verdade) antes de irem ao texto.

## 3. Fase A --- Experimentos (dados novos)

### 3.1 Corretude vs RDKit
- **Método:** um *script* Python parseia a mesma amostra em RDKit e na libsml (via
  os *bindings* ctypes) e compara **invariantes independentes de toolkit**:
  número de átomos pesados e número de ligações do grafo.
- **Nota metodológica crítica:** NÃO comparar SMILES canônico string-a-string ---
  cada toolkit tem canonicalização própria e as strings legitimamente diferem.
  A corretude aqui é **concordância estrutural** (contagens), não igualdade textual.
  Alinhar definições: nós do CSR da libsml = átomos pesados; usar
  `mol.GetNumAtoms()` (sem H explícitos) e `mol.GetNumBonds()` no RDKit.
- **Amostra:** Tox21 completo (7.831) + subconjunto do ChEMBL (100k moléculas).
- **Saída:** taxa de concordância (% de moléculas com contagens idênticas),
  discrepâncias caracterizadas (ex.: tratamento de estereoquímica ou átomos raros).
- **Entregável:** `benchmarks/correctness_vs_rdkit.py` + log.

### 3.2 Benchmark do OpenBabel
- **Método:** instalar OpenBabel (`pip install openbabel-wheel`; *fallback* apt
  `openbabel`) e medir *throughput* de parsing no Tox21 (mesmo protocolo de medição
  do RDKit --- dados em memória, mediana). Via `pybel.readstring('smi', ...)`.
- **Saída:** mol/s do OpenBabel no Tox21, para a tabela de comparação.
- **Risco:** instalação pode falhar no ambiente. *Plano B:* citar número de
  throughput da literatura com referência, marcando como tal.
- **Entregável:** `benchmarks/openbabel_baseline.py` + log.

### 3.3 Avaliação honesta do VME (GPU)
- **Método:** investigar `vme/tests/benchmark_chembl_gpu_multi` e isolar a
  **taxa de cálculo de descritores** (LogP/TPSA/MW) na GPU, comparada ao mesmo
  cálculo em CPU (1 e 12 threads, usando as funções `smiles_calculate_*` do módulo
  `smiles_properties.h`). Medir sobre um lote representativo do ChEMBL, com os
  grafos já parseados (isola o custo do descritor, não o do parsing).
- **Regra de honestidade:** o número do VME deve medir SOMENTE o cálculo de
  descritores na GPU; nunca um número fundido parse+GPU. Se não for possível
  isolar de forma limpa, aplicar o *Plano B* (§ decisão): rebaixar o VME a uma
  menção em trabalhos futuros e removê-lo do *abstract* e da arquitetura.
- **Saída:** descritores/s em CPU(1t), CPU(12t), GPU(VME) --- ou a decisão de
  rebaixamento documentada.
- **Entregável:** log de medição do VME.

### 3.4 Profiling (contadores de hardware, tese DOD)
- **Pré-requisito:** o usuário habilita perf rodando, na sessão,
  `! sudo sysctl -w kernel.perf_event_paranoid=1` (atual: 3, que bloqueia).
- **Método:** `perf stat -e cache-misses,cache-references,instructions,cycles` no
  benchmark de parsing da libsml. Reportar taxa de *cache-miss* e IPC. Para
  contraste, coletar os mesmos contadores no processo do RDKit parseando o mesmo
  dataset (evidência comparativa de localidade de memória).
- **Saída:** cache-miss rate e IPC de libsml vs RDKit.
- **Risco:** se o usuário optar por não habilitar perf, aplicar *Plano B*:
  suavizar a linguagem causal do texto ("consistente com localidade de cache" em
  vez de "por operar sobre memória contígua, paga custo menor").
- **Entregável:** log do `perf stat`.

### 3.5 Footprint de memória medido
- **Método:** `/usr/bin/time -v` (ou `/proc/self/status` VmHWM) sobre um processo
  que parseia e mantém em memória todos os grafos de um subconjunto grande do
  ChEMBL, na libsml e no RDKit. Reportar RSS de pico e bytes/molécula reais.
- **Saída:** bytes/molécula medidos (libsml vs RDKit), substituindo a conta do
  benzeno.
- **Entregável:** `benchmarks/memory_footprint.py`/`.c` + log.

### 3.6 Curva de escalabilidade
- **Método:** `benchmark_parse` no ChEMBL em 1, 2, 4, 6 e 12 threads (nível
  sintático). Calcular eficiência paralela (speedup / nº de threads).
- **Saída:** tabela/figura de *throughput* e eficiência por nº de threads.
- **Entregável:** log + figura (PNG via matplotlib ou tabela LaTeX).

## 4. Fase B --- Revisão do artigo (`papers/sbc_article/`)

Cada mudança consome números do `CANONICAL_RESULTS.md` atualizado:
1. Nova subseção **Corretude** em Resultados (§3.1).
2. Tabela de comparação expandida com **OpenBabel**; texto reconciliando escala
   (ChEMBL) e head-to-head (Tox21) de forma explícita (§3.2).
3. Subseção **Avaliação do VME** com números de GPU --- ou rebaixamento (§3.3).
4. Evidência de **profiling** e firmamento da linguagem DOD --- ou suavização (§3.4).
5. **Footprint medido** no lugar da conta do benzeno (§3.5).
6. **Figura de escalabilidade** (§3.6).
7. **Enxugar o related work ~30%**: cortar/condensar a subseção de hipergrafos e
   o excesso de detalhe em Morgan/canonicalização que não é usado pela contribuição.
8. **Declaração de disponibilidade** do artefato (URL do repositório GitHub).
9. Reequilibrar *abstract*/introdução: apresentar o número single-thread
   defensável (0,81M) ao lado do multi-thread; a tokenização SWAR (17,6M) sempre
   rotulada.
10. Corrigir o enquadramento "v0.1 / maturidade funcional".

## 5. Critérios de sucesso

1. Toda alegação numérica do artigo deriva do `CANONICAL_RESULTS.md`, medida nesta
   máquina.
2. Existe uma subseção de corretude com taxa de concordância real vs RDKit.
3. A comparação de desempenho tem ≥2 competidores (RDKit + OpenBabel) OU a
   limitação de 1 competidor é assumida com o OpenBabel citado da literatura.
4. O VME tem números de GPU OU foi honestamente rebaixado.
5. A tese DOD tem evidência de contador de hardware OU a linguagem foi suavizada.
6. O footprint é medido, não calculado à mão.
7. Existe figura de escalabilidade e declaração de disponibilidade.
8. O artigo compila sem erros nem referências indefinidas.

## 6. Riscos e mitigação
- **OpenBabel/perf/VME podem falhar** --- cada um tem *Plano B* explícito acima
  (literatura / suavização / rebaixamento). Tentar o rigoroso primeiro; cair no
  plano B só após falha real, documentando-a.
- **Definições de contagem desalinhadas na corretude** --- fixar "átomos pesados"
  e "ligações do grafo" em ambos os toolkits antes de comparar.
- **Inflar o paper** --- proibido reportar qualquer número não medido; o
  CANONICAL_RESULTS é o gate.

## 7. Fora de escopo
- Reescrever a tese (`papers/thesis/`) --- apenas o SBC nesta rodada.
- Trabalho de GNN (permanece adiado).
- Otimizar o código da libsml --- é medição e escrita, não desenvolvimento.
