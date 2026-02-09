# Handoff para Próxima Sessão - libsml GPU Optimization

## Contexto Rápido

Acabamos de otimizar o pipeline híbrido CPU+GPU de parsing de SMILES. **Performance saltou de 40k mol/s para 1.14M mol/s** (28× speedup!).

**Hardware:** APU AMD Ryzen 5500U (CPU+GPU compartilhados, memória unificada)
**Dataset:** ChEMBL 2.85M moléculas SMILES

---

## Jornada de Performance Completa

### Evolução Histórica

| Versão | Throughput | Técnica | Commit |
|--------|-----------|---------|--------|
| Baseline | 40k mol/s | Single-thread malloc | Inicial |
| Arena | 350k mol/s | Arena allocator | Anterior |
| OpenMP CPU | 1.05M mol/s | Multi-core paralelo | `9b2bcf6` |
| GPU Híbrido v1 | 580k mol/s | CPU parse + GPU compute | `b66ed21` |
| Bridge Paralelo | 580k mol/s | OpenMP no bridge (17.1%→10.6%) | `fd03016` |
| Batch Base 2 | 580k mol/s | Batch 16384 (2^14) | `fd03016` |
| **Shader Otimizado** | **1.14M mol/s** | **Readonly + predicação** | `3807129` |

**Ganho Total:** 40k → 1.14M = **28× speedup**

---

## Otimizações Implementadas (Esta Sessão)

### 1. Paralelização do Bridge (OpenMP + Prefix Sum)
- **Arquivo:** `vme/src/vme_bridge.c`
- **Técnica:** Pré-calcular offsets com prefix sum, loop principal paralelo
- **Ganho:** Bridge 17.1% → 8.9% (38% redução)
- **Commit:** `fd03016`

### 2. Batch Size Base 2
- **Descoberta:** GPU precisa de potências de 2 para workgroup alignment
- **Mudança:** Batch 10k → 16384 (2^14)
- **Ganho:** Workgroup utilization 100%, bridge para 8.9%
- **Commit:** `fd03016`

### 3. Shader Otimizado (BREAKTHROUGH!)
- **Arquivo:** `vme/shaders/logp_optimized.comp`
- **Técnicas:**
  - `readonly buffer` para weights → cache L1
  - Predicação: loop fixo de 128 iterações → menos divergência
  - Early exit otimizado fora do hot loop
- **Ganho:** GPU Dispatch 37.2% → 0.8% (98% redução!)
- **Throughput:** 580k → 1.14M mol/s (+96%)
- **Commit:** `3807129`

### 4. Multi-Descriptor Shader (Bônus)
- **Arquivo:** `vme/shaders/multi_descriptor.comp`
- **Conceito:** LogP + TPSA + MW em uma passada (fused loop)
- **Benefício:** 3× menos dispatches, ILP (Instruction Level Parallelism)

---

## Estado Atual (Profiling)

**Base completa 2.85M moléculas, batch 16384:**
```
Total Time: 2.5s
Throughput: 1.14M mol/s

Parse CPU:      40.9% ← GARGALO DOMINANTE
Bridge CPU→GPU: 29.5%
IO stdin:       28.6%
GPU Dispatch:   0.8%  ← COMPLETAMENTE OTIMIZADO
```

**Conclusão:** GPU está 100% otimizado. Gargalos agora são CPU-side (Parse, Bridge, IO).

---

## 📖 Arquivos para Ler (OBRIGATÓRIO)

**Leia ESTES arquivos antes de começar:**

1. **`benchmarks/PERFORMANCE_SUMMARY.md`** (PRINCIPAL)
   - Análise completa de todas otimizações
   - Code samples, técnicas aplicadas, lessons learned
   - Roadmap de próximas otimizações

2. **`benchmarks/OPTIMIZATION_RESULTS.md`**
   - Detalhes técnicos das fases 1-4
   - Breakdown de profiling
   - Resultados de batch scaling

3. **`CLAUDE.md`** (instruções do projeto)
   - Standards de código (C99, K&R, commits)
   - Arquitetura do projeto
   - Guidelines de desenvolvimento

---

## 🚀 Próximos Passos (Prioridade)

### ALTA PRIORIDADE

#### 1. Bridge SIMD Optimization (Ganho estimado: 10-20%)
**Gargalo Atual:** Bridge 29.5% do tempo total

**Arquivo:** `vme/src/vme_bridge.c` (linhas 60-99, loop de flatten)

**Problema:**
```c
// Loop escalar (não vectorizado)
for (int j = 0; j < num_atoms; j++) {
    mapped_atoms[base_offset + j] = (int)g->atoms[j].type;
}
```

**Solução:**
- AVX2 vectorization (`_mm256_loadu_si256`, `_mm256_storeu_si256`)
- Processar 8 atoms por iteração
- Prefetching: `__builtin_prefetch(g->atoms, 0, 3)`
- Tail handling para num_atoms % 8

**Referência:** Ver `benchmark_stdin_omp.c` para exemplos de SIMD com `-march=native`

**Validação:**
- Compilar com `-march=native -ftree-vectorize`
- Verificar assembly: `objdump -d vme_bridge.o | grep vmovdqu` (instruções AVX)
- Benchmark: esperar Bridge 29.5% → 20-24%

---

#### 2. IO Optimization com mmap (Ganho estimado: 10-15%)
**Gargalo Atual:** IO stdin 28.6% do tempo total

**Arquivo:** `benchmarks/src/benchmark_hybrid_full.c` (linhas 211-220, loop de leitura)

**Problema:**
```c
// fgets() faz syscall por linha (lento)
for (int i = 0; i < BATCH_SIZE; i++) {
    if (fgets(lines[i], 4096, stdin) == NULL) { ... }
}
```

**Solução:**
- mmap() do arquivo completo: `mmap(NULL, filesize, PROT_READ, MAP_PRIVATE, fd, 0)`
- Parsing in-place com `strtok_r()` ou busca manual de `\n`
- Zero-copy: apontar direto para regiões do mmap
- `madvise(MADV_SEQUENTIAL)` para prefetch

**Código esqueleto:**
```c
// Abrir arquivo
int fd = open(argv[1], O_RDONLY);
struct stat sb;
fstat(fd, &sb);
size_t filesize = sb.st_size;

// mmap
char* file_data = mmap(NULL, filesize, PROT_READ, MAP_PRIVATE, fd, 0);
madvise(file_data, filesize, MADV_SEQUENTIAL);

// Parse por batch
char* ptr = file_data;
for (batch...) {
    for (int i = 0; i < BATCH_SIZE; i++) {
        char* line_end = strchr(ptr, '\n');
        size_t len = line_end - ptr;
        memcpy(lines[i], ptr, len);
        lines[i][len] = '\0';
        ptr = line_end + 1;
    }
    // ... processo normal
}

munmap(file_data, filesize);
```

**Validação:**
- Benchmark: esperar IO 28.6% → 15-20%
- Verificar com `strace` que não há mais syscalls `read()`

---

#### 3. Parse CPU SIMD (Ganho estimado: 5-10%, DIFÍCIL)
**Gargalo Atual:** Parse 40.9% (DOMINANTE, mas hard to optimize)

**Arquivo:** `include/smiles.h` (tokenizer e parser)

**Problema:** Parsing tem muitas dependências de dados (state machine)

**Opções:**
- SIMD para busca de caracteres especiais (`()[]=@#`)
- Especulação: parsear múltiplas moléculas em paralelo (já feito com OpenMP)
- **Realisticamente:** Parse é bounded por lógica, não memória

**Recomendação:** Deixar para ÚLTIMO (ROI baixo, complexidade alta)

---

### MÉDIA PRIORIDADE

#### 4. Teste em GPU Dedicada
**Objetivo:** Validar se batch sizes maiores (32k-64k) funcionam sem APU constraints

**Hardware sugerido:** NVIDIA RTX ou AMD Radeon

**Mudanças necessárias:**
- Remover zero-copy (usar `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`)
- Adicionar transfers explícitos: `vkCmdCopyBuffer()`
- Testar batch 32768, 65536

**Ganho esperado:** 1.14M → 1.5-2M mol/s (GPU dedicada tem mais compute power)

---

#### 5. API de Propriedades Múltiplas
**Objetivo:** Expor `multi_descriptor.comp` via API pública

**Arquivo novo:** `vme/include/vme_properties.h`

**API sugerida:**
```c
typedef enum {
    VME_PROPERTY_LOGP = 1 << 0,
    VME_PROPERTY_TPSA = 1 << 1,
    VME_PROPERTY_MW   = 1 << 2,
} VmePropertyFlags;

void vme_compute_properties(
    VmeEngine* engine,
    SmilesGraph** graphs,
    int count,
    VmePropertyFlags flags,
    float* out_logp,
    float* out_tpsa,
    float* out_mw
);
```

**Benefício:** Usuários calculam 3 propriedades com custo de 1

---

### BAIXA PRIORIDADE

#### 6. Documentação VitePress
**Objetivo:** Adicionar página sobre GPU acceleration

**Arquivo:** `docs/guide/gpu-acceleration.md`

**Conteúdo:**
- Quando usar GPU vs CPU
- Benchmarks comparativos
- Como compilar com suporte Vulkan
- Troubleshooting APU vs discrete GPU

---

#### 7. Paper/Thesis Update
**Objetivo:** Adicionar seção sobre GPU optimization na metodologia

**Arquivos:** `papers/sbc/metodologia.tex`, `papers/thesis/metodologia.tex`

**Conteúdo:**
- Arquitetura híbrida CPU+GPU
- Técnicas de otimização (readonly buffers, predicação, prefix sum)
- Comparação com frameworks (RDKit, OpenBabel)

---

## Comandos Úteis

### Compilar e Testar
```bash
cd benchmarks/src
make benchmark_hybrid_full

# Teste rápido (100k moléculas)
head -100000 ../datasets/chembl/chembl_smiles_only.txt | ./benchmark_hybrid_full

# Base completa
cat ../datasets/chembl/chembl_smiles_only.txt | ./benchmark_hybrid_full

# Batch customizado
./benchmark_hybrid_full --batch-size 8192 < dataset.txt
```

### Profiling
```bash
# Perf para CPU
perf record -F 99 -g ./benchmark_hybrid_full < dataset.txt
perf report

# Ver vectorização do compilador
gcc -O3 -march=native -ftree-vectorizer-verbose=2 -c vme_bridge.c

# Ver assembly
objdump -d vme_bridge.o | less
```

### Git
```bash
# Retornar ao estado atual
git checkout f3555fa

# Ver commits recentes
git log --oneline --graph -10

# Diff de performance
git diff b66ed21..f3555fa benchmarks/
```

---

## Estrutura de Arquivos Críticos

```
libsml/
├── benchmarks/
│   ├── PERFORMANCE_SUMMARY.md        ← LEIA PRIMEIRO
│   ├── OPTIMIZATION_RESULTS.md       ← LEIA SEGUNDO
│   ├── test_batch_scaling.sh         ← Script de teste
│   └── src/
│       ├── benchmark_hybrid_full.c   ← Main benchmark
│       ├── benchmark_stdin_omp.c     ← CPU-only baseline
│       └── Makefile
├── vme/
│   ├── include/
│   │   ├── vme_core.h                ← Vulkan API
│   │   ├── vme_bridge.h              ← CPU→GPU transfer
│   │   └── vme_protocol.h            ← Data structures
│   ├── src/
│   │   ├── vme_core.c                ← Vulkan impl
│   │   └── vme_bridge.c              ← ⚠️ OTIMIZAR (Bridge SIMD)
│   └── shaders/
│       ├── logp_optimized.comp       ← Shader otimizado (atual)
│       └── multi_descriptor.comp     ← Multi-propriedade
├── include/
│   └── smiles.h                      ← Parser (Parse SIMD difícil)
└── CLAUDE.md                         ← Project guidelines
```

---

## Checklist para Nova Sessão

**Ao começar:**
- [ ] Ler `benchmarks/PERFORMANCE_SUMMARY.md` (10 min)
- [ ] Ler `benchmarks/OPTIMIZATION_RESULTS.md` (5 min)
- [ ] Revisar `CLAUDE.md` (padrões de código)
- [ ] Verificar commit atual: `git log --oneline -1` (deve ser `f3555fa`)

**Escolher prioridade:**
- [ ] ALTA 1: Bridge SIMD (10-20% ganho, médio esforço)
- [ ] ALTA 2: IO mmap (10-15% ganho, fácil)
- [ ] ALTA 3: Parse SIMD (5-10% ganho, DIFÍCIL - evitar)

**Workflow:**
1. Implementar otimização
2. Compilar: `make benchmark_hybrid_full`
3. Testar: `head -100000 dataset | ./benchmark_hybrid_full`
4. Validar ganho no profiling breakdown
5. Teste completo: `cat dataset | ./benchmark_hybrid_full`
6. Commit com mensagem detalhada (ver padrão em `git log`)
7. Atualizar `PERFORMANCE_SUMMARY.md` com novos resultados

---

## Meta de Performance

**Atual:** 1.14M mol/s
**Target realista:** 1.3-1.4M mol/s (com Bridge SIMD + IO mmap)
**Target stretch:** 1.5M mol/s (requer Parse SIMD - difícil)
**Limite teórico APU:** ~1.6M mol/s (bound por memória bandwidth)

---

## Notas Importantes

1. **APU vs Discrete GPU:** Código atual é zero-copy otimizado para APU. GPU dedicada precisa de transfers explícitos.

2. **Batch Size:** 16384 (2^14) é sweet spot para APU. Discrete GPU pode usar 32k-64k.

3. **Shader já otimizado:** GPU Dispatch está em 0.8%, não há juice a espremer ali. Foco é CPU-side agora.

4. **OpenMP já usado:** Parse já é paralelo. Bridge também. Ganhos virão de SIMD e IO.

5. **Commits importantes:**
   - `b66ed21`: Hybrid inicial (580k)
   - `fd03016`: Bridge paralelo + batch tuning
   - `3807129`: Shader otimizado (1.14M) ← ESTADO ATUAL
   - `f3555fa`: Docs completas

---

## Contato com Sessão Anterior

Se tiver dúvidas sobre decisões técnicas, consulte:
- `git log --all --grep="feat(vme)" --grep="feat(bench)"` (commits relevantes)
- `git show 3807129` (ver diff do shader otimizado)
- `git blame vme/src/vme_bridge.c` (ver quem escreveu cada linha)

---

**BOA SORTE! O caminho para 1.5M mol/s está pavimentado. Bridge SIMD + IO mmap são low-hanging fruits. GO GET IT! 🚀**
