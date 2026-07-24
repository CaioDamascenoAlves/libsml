# Fortalecimento do artigo SBC — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Coletar os dados experimentais faltantes (corretude, OpenBabel, VME/GPU, profiling, footprint medido, escalabilidade) e revisar o artigo SBC para que toda alegação seja sustentada por evidência medida.

**Architecture:** Fase A executa seis experimentos independentes, cada um gravando log e anexando resultados a `benchmarks/CANONICAL_RESULTS.md`. Fase B revisa `papers/sbc_article/` consumindo esses números. Cada experimento tem um plano B explícito caso o caminho rigoroso falhe.

**Tech Stack:** C99 (GCC, benchmark_parse), Python 3 + RDKit 2025.09.3 + OpenBabel + ctypes, Vulkan/VME, Linux perf, matplotlib, LaTeX.

## Global Constraints

- Máquina de referência: AMD Ryzen 5 5500U (6C/12T, AVX2), Linux. Medir nesta máquina, nesta sessão.
- **Nada vai ao texto sem estar medido e registrado em `benchmarks/CANONICAL_RESULTS.md`.** Proibido reportar número não medido.
- **Corretude = concordância estrutural** (átomos pesados, ligações), NUNCA igualdade de SMILES canônico entre toolkits.
- Cada experimento tenta o caminho rigoroso primeiro; só cai no plano B após falha real, documentando-a.
- Datasets: ChEMBL `benchmarks/datasets/chembl/chembl_smiles_only.txt` (2,85M, SMILES puro); Tox21 `benchmarks/datasets/tox21/tox21.csv` (7.831, coluna `smiles`).
- Idioma: PT-BR em texto/prosa do artigo; EN em código/commits.
- Diretório de logs: `benchmarks/results/canonical_2026-07-24/`.

---

## FASE A — Experimentos

### Task 1: Corretude estrutural vs RDKit

**Files:**
- Create: `benchmarks/correctness_vs_rdkit.py`
- Create: `benchmarks/results/canonical_2026-07-24/correctness.log`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Consumes: `bindings/python/libsml.so` (rebuild se necessário), Tox21 + ChEMBL 100k.
- Produces: taxa de concordância de contagens (átomos pesados, ligações) libsml vs RDKit.

- [ ] **Step 1: Garantir libsml.so atual**
```bash
cd /home/caio/Desktop/libsml
gcc -shared -fPIC -I include -o bindings/python/libsml.so bindings/python/libsml_shim.c -lm
nm -D bindings/python/libsml.so | grep -E "smiles_parse$|smiles_atom_count|smiles_bond_count" | head
```
Expected: os três símbolos aparecem como `T` (exportados).

- [ ] **Step 2: Escrever `benchmarks/correctness_vs_rdkit.py`**

O script deve: carregar SMILES do Tox21 (coluna `smiles`) e das primeiras 100.000 linhas do ChEMBL; para cada molécula, obter do RDKit `m=Chem.MolFromSmiles(s)`, `m.GetNumAtoms()` (átomos pesados) e `m.GetNumBonds()`; obter da libsml via ctypes (`smiles_parse` → `smiles_atom_count`/`smiles_bond_count`, com `argtypes/restype` configurados: `smiles_parse` retorna `c_void_p`, os counts recebem `c_void_p` e retornam `c_int`, `smiles_graph_free` recebe `c_void_p`). Comparar as contagens. Contabilizar: total, ambos parsearam, concordância de átomos, concordância de ligações, e caracterizar as discrepâncias (imprimir 10 exemplos). Suprimir logs do RDKit (`RDLogger.DisableLog`).

Nota: contar apenas moléculas que AMBOS parseiam com sucesso; reportar separadamente os casos em que um parseia e o outro não.

- [ ] **Step 3: Rodar e capturar**
```bash
cd /home/caio/Desktop/libsml/benchmarks
python3 correctness_vs_rdkit.py 2>&1 | tee results/canonical_2026-07-24/correctness.log
```
Expected: linhas com `n=`, `% concordância átomos`, `% concordância ligações`, e exemplos de discrepância. Anotar as taxas.

- [ ] **Step 4: Registrar no CANONICAL_RESULTS.md**
Adicionar seção "Corretude estrutural vs RDKit" com: amostra (n), % concordância de átomos e ligações, e a caracterização das discrepâncias (ex.: estereoquímica, átomos raros). Comando de reprodução.

- [ ] **Step 5: Commit**
```bash
git add benchmarks/correctness_vs_rdkit.py benchmarks/results/canonical_2026-07-24/correctness.log benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): structural correctness vs RDKit (atom/bond counts)"
```

---

### Task 2: Baseline OpenBabel

**Files:**
- Create: `benchmarks/openbabel_baseline.py`
- Create: `benchmarks/results/canonical_2026-07-24/openbabel.log`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Produces: throughput de parsing do OpenBabel no Tox21 (mol/s), OU decisão de plano B.

- [ ] **Step 1: Instalar OpenBabel**
```bash
cd /home/caio/Desktop/libsml
pip install --quiet openbabel-wheel 2>&1 | tail -2 || sudo apt-get install -y openbabel python3-openbabel 2>&1 | tail -2
python3 -c "from openbabel import pybel; print('pybel OK')"
```
Expected: `pybel OK`. **Se falhar** (ambos os métodos): PARAR o caminho rigoroso, aplicar Plano B (Step 4b) e pular Steps 2-4a.

- [ ] **Step 2: Escrever `benchmarks/openbabel_baseline.py`**
Carregar os SMILES do Tox21 (coluna `smiles`) em memória; cronometrar um laço `pybel.readstring("smi", s)` (mesmo protocolo do baseline RDKit: dados em memória, warm-up, mediana de 3 execuções). Reportar mol/s.

- [ ] **Step 3: Rodar e capturar**
```bash
cd /home/caio/Desktop/libsml/benchmarks
python3 openbabel_baseline.py 2>&1 | tee results/canonical_2026-07-24/openbabel.log
```
Expected: `OpenBabel ... mediana=X mol/s`.

- [ ] **Step 4a: Registrar no CANONICAL_RESULTS** o throughput medido do OpenBabel (Tox21, single-thread), ao lado do RDKit.

- [ ] **Step 4b (PLANO B, só se Step 1 falhar): Citar da literatura**
Registrar no CANONICAL_RESULTS que o OpenBabel não pôde ser instalado no ambiente e que seu throughput será citado da literatura (`\cite{openbabel2011}`), marcado explicitamente como não medido localmente.

- [ ] **Step 5: Commit**
```bash
git add benchmarks/openbabel_baseline.py benchmarks/results/canonical_2026-07-24/ benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): OpenBabel parsing baseline on Tox21 (or literature fallback)"
```

---

### Task 3: Avaliação honesta do VME (GPU)

**Files:**
- Create: `benchmarks/results/canonical_2026-07-24/vme_descriptors.log`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Produces: taxa de cálculo de descritores (LogP/TPSA/MW) em CPU(1t), CPU(12t) e GPU(VME) — OU a decisão documentada de rebaixar o VME.

- [ ] **Step 1: Investigar o que o benchmark de GPU mede**
```bash
cd /home/caio/Desktop/libsml
grep -nE "clock|time|mol/s|throughput|smiles_calculate|vme_|dispatch|main\(" vme/tests/benchmark_chembl_gpu_multi.c | head -30
```
Determinar se ele isola o cálculo de descritores na GPU (bom) ou se funde parse+GPU (número enganoso). Registrar o achado.

- [ ] **Step 2: Medir descritores em CPU (referência honesta)**
Usar as funções `smiles_calculate_logp/tpsa/molecular_weight` (módulo `smiles_properties.h`) sobre grafos já parseados de um lote do ChEMBL (ex.: 500k), em 1 e 12 threads. Se não houver harness, escrever um mínimo que: parseia o lote, e então cronometra SOMENTE o laço de cálculo dos três descritores. Reportar descritores/s.

- [ ] **Step 3: Medir descritores na GPU (VME)**
Rodar `vme/tests/benchmark_chembl_gpu_multi` (ou o harness VME apropriado) isolando o cálculo de descritores na GPU sobre o MESMO lote. A medida deve excluir o tempo de parsing. Reportar descritores/s da GPU.
Expected: números CPU(1t), CPU(12t), GPU(VME) para o mesmo lote.

- [ ] **Step 4: Decisão de honestidade**
Se o número da GPU puder ser isolado de forma limpa (só descritores), registrar os três valores no CANONICAL_RESULTS. **Se não for possível isolar** (só existe número fundido parse+GPU): registrar a impossibilidade e marcar a DECISÃO DE REBAIXAMENTO do VME (será removido do abstract/arquitetura na Fase B, virando trabalho futuro). Não reportar número fundido.

- [ ] **Step 5: Commit**
```bash
git add benchmarks/results/canonical_2026-07-24/vme_descriptors.log benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): VME GPU descriptor throughput vs CPU (or demotion decision)"
```

---

### Task 4: Profiling com perf (tese DOD)

**Files:**
- Create: `benchmarks/results/canonical_2026-07-24/perf.log`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Consumes: `perf` habilitado (pré-requisito do usuário).
- Produces: cache-miss rate e IPC de libsml vs RDKit — OU decisão de suavizar a linguagem DOD.

- [ ] **Step 1: Verificar se o perf está habilitado**
```bash
cat /proc/sys/kernel/perf_event_paranoid
perf stat -e instructions true 2>&1 | grep -iE "instructions|not permitted|paranoid" | head
```
Expected: valor ≤ 1 e o `perf stat` retorna contadores. **Se `not permitted`/paranoid alto:** pedir ao usuário para rodar `! sudo sysctl -w kernel.perf_event_paranoid=1`; se recusado, aplicar Plano B (Step 4b) e pular Steps 2-4a.

- [ ] **Step 2: Perfilar a libsml**
```bash
cd /home/caio/Desktop/libsml
BIN=build/benchmarks/benchmark_parse; make bench-parse >/dev/null 2>&1
perf stat -e cache-misses,cache-references,instructions,cycles "$BIN" benchmarks/datasets/chembl/chembl_smiles_only.txt 0x00 1 2>&1 | tee benchmarks/results/canonical_2026-07-24/perf.log
```
Expected: contadores; calcular cache-miss rate = cache-misses/cache-references e IPC = instructions/cycles.

- [ ] **Step 3: Perfilar o RDKit (contraste)**
Rodar `perf stat` com os mesmos eventos sobre um `python3 -c` que parseia o mesmo ChEMBL (subconjunto) com RDKit. Anexar ao log. Reportar cache-miss rate e IPC de ambos.

- [ ] **Step 4a: Registrar no CANONICAL_RESULTS** o cache-miss rate e IPC de libsml vs RDKit, sustentando a tese de localidade de memória.

- [ ] **Step 4b (PLANO B): Suavizar** — registrar que o profiling não pôde ser executado e que a linguagem causal DOD será suavizada ("consistente com localidade de cache") na Fase B.

- [ ] **Step 5: Commit**
```bash
git add benchmarks/results/canonical_2026-07-24/perf.log benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): perf cache/IPC counters libsml vs RDKit (or soften decision)"
```

---

### Task 5: Footprint de memória medido

**Files:**
- Create: `benchmarks/memory_footprint.py`
- Create: `benchmarks/results/canonical_2026-07-24/memory.log`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Produces: bytes/molécula reais (RSS de pico) para libsml e RDKit.

- [ ] **Step 1: Medir RSS da libsml**
Escrever/usar um programa C que parseia um subconjunto grande do ChEMBL (ex.: 500k) mantendo os grafos vivos (arena), e ao final imprime `VmHWM` de `/proc/self/status`. Calcular bytes/molécula = (VmHWM − baseline) / n.
```bash
cd /home/caio/Desktop/libsml
# medir baseline (processo que só aloca a arena, sem parsear) e o processo cheio
```

- [ ] **Step 2: Medir RSS do RDKit**
Escrever `benchmarks/memory_footprint.py` que carrega o mesmo subconjunto em objetos `Mol` do RDKit, mantendo a lista viva, e lê `VmHWM`. Subtrair o baseline do interpretador Python (medir um processo que só importa RDKit sem parsear) para isolar o custo por molécula. Reportar bytes/molécula.
```bash
python3 benchmarks/memory_footprint.py 2>&1 | tee benchmarks/results/canonical_2026-07-24/memory.log
```
Expected: RSS de pico e bytes/molécula de ambos, com o baseline subtraído e a metodologia (subtração do baseline) anotada.

- [ ] **Step 3: Registrar no CANONICAL_RESULTS** os bytes/molécula medidos (libsml vs RDKit), substituindo a estimativa do benzeno. Anotar a ressalva do overhead do interpretador Python no lado do RDKit.

- [ ] **Step 4: Commit**
```bash
git add benchmarks/memory_footprint.py benchmarks/results/canonical_2026-07-24/memory.log benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): measured memory footprint (RSS/molecule) libsml vs RDKit"
```

---

### Task 6: Curva de escalabilidade

**Files:**
- Create: `benchmarks/results/canonical_2026-07-24/scaling.log`
- Create: `papers/sbc_article/figs/scaling.png`
- Modify: `benchmarks/CANONICAL_RESULTS.md`

**Interfaces:**
- Produces: throughput e eficiência paralela em 1/2/4/6/12 threads + figura.

- [ ] **Step 1: Medir throughput por nº de threads**
```bash
cd /home/caio/Desktop/libsml
make bench-parse >/dev/null 2>&1
BIN=build/benchmarks/benchmark_parse; CH=benchmarks/datasets/chembl/chembl_smiles_only.txt
for t in 1 2 4 6 12; do "$BIN" "$CH" 0x00 $t; done 2>&1 | tee benchmarks/results/canonical_2026-07-24/scaling.log
```
Expected: 5 linhas de throughput. Calcular eficiência = (throughput_t / throughput_1) / t.

- [ ] **Step 2: Gerar a figura**
```bash
python3 -c "import matplotlib" 2>/dev/null && echo "matplotlib OK" || pip install --quiet matplotlib
mkdir -p papers/sbc_article/figs
```
Escrever um pequeno script que lê os valores medidos e plota throughput (e/ou eficiência) vs nº de threads, salvando em `papers/sbc_article/figs/scaling.png` (rótulos em PT-BR). **Se matplotlib indisponível:** plano B — gerar uma tabela LaTeX em vez de figura.

- [ ] **Step 3: Registrar no CANONICAL_RESULTS** a tabela throughput/eficiência por thread.

- [ ] **Step 4: Commit**
```bash
git add benchmarks/results/canonical_2026-07-24/scaling.log papers/sbc_article/figs/ benchmarks/CANONICAL_RESULTS.md
git commit -m "bench(canonical): parse scaling 1-12 threads + figure"
```

---

## FASE B — Revisão do artigo

### Task 7: Revisar Resultados (corretude, comparação, VME, footprint, escala)

**Files:**
- Modify: `papers/sbc_article/main.tex`

**Interfaces:**
- Consumes: todos os números do `benchmarks/CANONICAL_RESULTS.md` atualizado.

- [ ] **Step 1: Abstract/introdução — reequilibrar ênfase**
Ajustar `main.tex` (abstract, resumo, e o parágrafo de contribuição da intro) para apresentar o número single-thread defensável (0,81M) explicitamente ao lado do multi-thread (5,33M); manter a tokenização SWAR (17,6M) sempre rotulada como tal.

- [ ] **Step 2: Nova subseção Corretude**
Após "Throughput de Parsing", adicionar `\subsection{Validação de Corretude}` reportando a taxa de concordância estrutural com o RDKit (Task 1) e caracterizando as discrepâncias. Deixar explícito que a comparação é por invariantes, não por SMILES canônico.

- [ ] **Step 3: Expandir a comparação (OpenBabel + reconciliação)**
Atualizar a subseção "Comparação" e a Tabela `tab:rdkit` para incluir o OpenBabel (Task 2) — ou, no plano B, citá-lo da literatura no texto. Adicionar uma frase reconciliando explicitamente que a escala (ChEMBL/12t) e o head-to-head (Tox21/1t) são experimentos distintos e por quê.

- [ ] **Step 4: Avaliação do VME**
Se a Task 3 produziu números de GPU: adicionar `\subsection{Avaliação do VME}` com a tabela CPU(1t/12t) vs GPU(VME) para descritores. Se a Task 3 decidiu rebaixar: REMOVER o VME do abstract/resumo e a subseção 3.4 da arquitetura, e movê-lo para uma frase em Trabalhos Futuros.

- [ ] **Step 5: Footprint medido**
Substituir a subseção "Footprint de Memória" (conta do benzeno) pelos bytes/molécula medidos (Task 5), com a ressalva metodológica.

- [ ] **Step 6: Figura de escalabilidade**
Adicionar `\begin{figure}...\includegraphics{figs/scaling.png}...\end{figure}` (ou a tabela do plano B) na subseção de throughput, com análise da eficiência paralela.

- [ ] **Step 7: Evidência de profiling**
Se a Task 4 produziu contadores: adicionar o cache-miss rate/IPC (libsml vs RDKit) na subseção CSR/DOD ou nos resultados, firmando a linguagem causal. Se plano B: suavizar a linguagem causal DOD onde ela aparece (§ arquitetura e § comparação).

- [ ] **Step 8: Compilar e verificar**
```bash
cd /home/caio/Desktop/libsml/papers/sbc_article
pdflatex -interaction=nonstopmode main.tex < /dev/null >/tmp/s1.log 2>&1
bibtex main >/tmp/sb.log 2>&1
pdflatex -interaction=nonstopmode main.tex < /dev/null >/tmp/s2.log 2>&1
pdflatex -interaction=nonstopmode main.tex < /dev/null >/tmp/s3.log 2>&1
grep -icE "undefined|didn't find" /tmp/s3.log /tmp/sb.log
```
Expected: 0 indefinidas, PDF gerado. Confirmar que todo número novo bate com o CANONICAL_RESULTS.

- [ ] **Step 9: Commit**
```bash
cd /home/caio/Desktop/libsml
git add papers/sbc_article/main.tex
git commit -m "paper(sbc): add correctness, OpenBabel, VME eval, measured footprint, scaling"
```

---

### Task 8: Enxugar related work + disponibilidade + finalizar

**Files:**
- Modify: `papers/sbc_article/related_work.tex`, `papers/sbc_article/main.tex`

- [ ] **Step 1: Enxugar o related work (~30%)**
Em `related_work.tex`: condensar/remover a subseção "Hipergrafos e Representação Química Avançada" (a libsml usa grafos simples) e reduzir o detalhe excessivo de Morgan/canonicalização que não é central à contribuição de parsing. Preservar as citações ainda usadas; remover do texto o que virar órfão só se a citação não for usada em nenhum outro lugar.

- [ ] **Step 2: Declaração de disponibilidade + fix "v0.1"**
Em `main.tex`: adicionar uma frase de disponibilidade do artefato (URL `https://github.com/CaioDamascenoAlves/libsml`) --- na introdução ou em nota de rodapé. Corrigir o enquadramento "maturidade funcional (v0.1)" para algo coerente (ex.: remover o "v0.1" ou trocar por "biblioteca funcional").

- [ ] **Step 3: Recompilar e verificação final**
```bash
cd /home/caio/Desktop/libsml/papers/sbc_article
for i in 1 2; do pdflatex -interaction=nonstopmode main.tex < /dev/null >/tmp/f.log 2>&1; done
bibtex main >/tmp/fb.log 2>&1; pdflatex -interaction=nonstopmode main.tex < /dev/null >/tmp/f.log 2>&1
echo "undefined: $(grep -icE 'undefined|didn.t find' /tmp/f.log /tmp/fb.log)"
grep -cE "Overfull \\\\hbox" /tmp/f.log
pdfinfo main.pdf | grep Pages
```
Expected: 0 indefinidas, PDF gerado.

- [ ] **Step 4: Grep final por número órfão**
```bash
cd /home/caio/Desktop/libsml
grep -nE "1024\+|76 bytes|10 milhões|265×" papers/sbc_article/*.tex || echo "OK: sem estimativas antigas"
```
Expected: `OK: sem estimativas antigas` (a conta do benzeno saiu).

- [ ] **Step 5: Commit**
```bash
git add papers/sbc_article/
git commit -m "paper(sbc): trim related work, add artifact availability, fix framing"
```

---

## Notas de execução

- Fase A: Tasks 1, 5, 6 são independentes e sempre executáveis. Tasks 2 (OpenBabel), 3 (VME) e 4 (perf) têm dependências externas/plano B — se caírem no plano B, a Fase B reflete a decisão.
- Fase B (Tasks 7, 8) é sequencial e depende da Fase A concluída (o CANONICAL_RESULTS precisa estar completo antes de escrever).
- Se qualquer experimento produzir número que enfraqueça uma alegação, o texto se ajusta à realidade medida — não se preserva alegação antiga.
