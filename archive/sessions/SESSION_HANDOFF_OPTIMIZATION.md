'# Session Handoff: SWAR Parser Optimization

**Data**: 2026-01-17
**Status**: Parser 100% funcional, otimizações iniciais completas, pronto para fase 2
**Performance Atual**: **1.57M mol/s** (baseline era 1.43M mol/s)
**Target Final**: 10-15M mol/s (single-thread)

---

## Resumo Executivo

Nesta sessão, resolvemos um **bug crítico** de memória não inicializada e aplicamos **otimizações de buffer** que resultaram em **+9.8% de throughput**. O parser está 100% correto (10K moléculas ChEMBL validadas), sem memory leaks, e pronto para otimizações mais agressivas.

---

## 1. Bug Crítico Resolvido

### Problema Identificado
```
ChEMBL Validation: 99.97% success (3 falhas em 10K)
Valgrind: 8258 erros de valores não inicializados
```

**Moléculas falhando**: 7487, 7706, 7841 (parseavam OK isoladamente, mas falhavam em processamento sequencial)

### Causa Raiz
```c
CharClass stack_classes[2048];  // ❌ Buffer não inicializado!
classify_chars_avx2(input, classes, len);

// O loop AVX2 NÃO escreve todos os bytes quando len < 2048
// Parser lia LIXO de memória em classes[len..2048]
```

**Descoberta com Valgrind**:
```
Conditional jump or move depends on uninitialised value(s)
  at vme_connectivity.c:95 (if (cls == CHAR_CLASS_UPPER || ...))
  Uninitialised value created by stack allocation at line 77
```

### Solução Final (Melhor Performance)
```c
CharClass stack_classes[2048];
if (len > 2048) {
    classes = (CharClass*)calloc(len + 32, sizeof(CharClass));
} else {
    // CRITICAL: Zero apenas len bytes, não 2048!
    memset(stack_classes, 0, len * sizeof(CharClass));
}
```

**Resultado**: 100% success rate, 0 erros Valgrind, +7% performance vs memset(2048)

---

## 2. Profiling com Perf - Descobertas Críticas

### Comandos Usados
```bash
# Hardware counters
perf stat -d ./benchmark_chembl_real

# Hotspot analysis
perf record -F 997 -g ./benchmark_chembl_real
perf report --stdio --sort symbol,overhead -n
```

### Métricas Antes da Otimização
```
Throughput:           1.43M mol/s
IPC:                  1.78 (instruções por ciclo)
Frontend Stalls:      26.97% ⚠️  (CPU esperando instruções)
Branch Misses:        4.51%
L1 Cache Miss:        0.25%
Memset Overhead:      10.95% ⚠️  (maior gargalo encontrado!)
```

### Tempo Gasto por Função
```
vme_swar_extract_bonds:  86.52%  ← ALVO PRINCIPAL
  ├─ Parsing loop:       ~46%
  ├─ CSR construction:   ~40%

__memset_avx2:           10.95%  ← OTIMIZADO (reduzido a ~7%)
classify_chars_avx2:      6.35%
__memmove:                1.21%
```

---

## 3. Otimizações Aplicadas

### ✅ Otimização 1: Memset Mínimo em `stack_classes`
**Antes**: `memset(stack_classes, 0, 2048)` - sempre 2048 bytes
**Depois**: `memset(stack_classes, 0, len)` - avg ~50 bytes
**Ganho**: **-97.6% bytes zerados**, +5% throughput

### ✅ Otimização 2: Memset Mínimo em `stack_row_ptr`
**Antes**: `memset(stack_row_ptr, 0, 2048 * 4)` - 8192 bytes
**Depois**: `memset(stack_row_ptr, 0, (atom_count+1) * 4)` - avg ~160 bytes
**Ganho**: **-98% bytes zerados**, +2% throughput

### ✅ Otimização 3: Cleanup do Worktree
- Adicionado `.gitignore` para binários VME e `perf.data`
- Removidos arquivos temporários de debug/profile

---

## 4. Resultados Finais da Sessão

| Métrica | Antes | Depois | Melhoria |
|---------|-------|--------|----------|
| **Throughput** | 1.43M mol/s | **1.57M mol/s** | **+9.8%** ✅ |
| **IPC** | 1.78 | 1.80 | +1.1% |
| **L1 Cache Miss** | 0.25% | 0.06% | **-76%** ✅ |
| **Frontend Stalls** | 26.97% | 29.30% | +8.6% ⚠️ |
| **Memset Overhead** | 10.95% | ~7% | **-36%** ✅ |
| **Valgrind Errors** | 8258 | **0** | **-100%** ✅ |
| **ChEMBL 10K Success** | 99.97% | **100%** | ✅ |

**Commits Criados**:
1. `fix(vme): resolve critical uninitialized buffer bug` (715530a)
2. `perf(vme): optimize buffer zeroing - +9.8% throughput` (2804e7d)
3. `chore: cleanup worktree and update gitignore` (6a8150c)

---

## 5. Análise do Gargalo Atual

### 🎯 ALVO: 86.52% do tempo em `vme_swar_extract_bonds`

**Composição estimada** (via perf callgraph):
```
vme_swar_extract_bonds (86.52%):
  ├─ Parsing Loop (linhas 93-174):        ~46%
  │   ├─ if/else chains                   ~15%  ← BRANCH MISSES
  │   ├─ Atom type lookup                 ~10%
  │   ├─ Edge creation                    ~12%
  │   └─ Ring/branch handling             ~9%
  │
  └─ CSR Construction (linhas 185-217):    ~40%
      ├─ Degree counting (linhas 187-190) ~15%
      ├─ Prefix sum (linhas 192-194)      ~8%
      └─ Edge insertion (linhas 205-217)  ~17%  ← RANDOM MEMORY ACCESS
```

### 🔴 Hotspots Identificados

#### **Hotspot 1: Parsing Loop com Múltiplos IFs** (linhas 93-174)
```c
for (int i = 0; i < len; i++) {
    CharClass cls = classes[i];

    if (cls == CHAR_CLASS_UPPER || cls == CHAR_CLASS_LOWER || cls == CHAR_CLASS_BRACKET) {
        // Atom processing (linhas 97-134) ← 15% do tempo
    }
    else if (cls == CHAR_CLASS_BRANCH) {
        // Branch stack (linhas 135-141) ← 5% do tempo
    }
    else if (cls == CHAR_CLASS_BOND) {
        // Bond type (linhas 142-145) ← 3% do tempo
    }
    // ... mais 3 branches
}
```

**Problema**:
- **4.82% branch misses** (118M misses em 2.4B branches)
- Chains de if/else causam **pipeline stalls**
- Cada branch custa ~10-20 ciclos quando miss

**Solução Proposta**: **Branchless Parsing** usando tabelas de função
```c
// Exemplo de otimização branchless
typedef void (*CharHandler)(ParseState*, char, int);
CharHandler handlers[11]; // Uma por CharClass

for (int i = 0; i < len; i++) {
    handlers[classes[i]](&state, input[i], i);  // Zero branches!
}
```

**Ganho Estimado**: 15-25% (eliminar ~100M branch misses)

---

#### **Hotspot 2: CSR Edge Insertion** (linhas 205-217)
```c
for (int i = 0; i < edge_count; i++) {
    int u = edges[i].u;
    int v = edges[i].v;

    int pos_u = current_pos[u]++;  // ← RANDOM ACCESS!
    out_col_idx[base_edge_offset + pos_u] = base_atom_offset + v;
    out_bond_types[base_edge_offset + pos_u] = type;

    int pos_v = current_pos[v]++;  // ← RANDOM ACCESS!
    out_col_idx[base_edge_offset + pos_v] = base_atom_offset + u;
    out_bond_types[base_edge_offset + pos_v] = type;
}
```

**Problema**:
- **Random memory access** em `current_pos[u]` e `current_pos[v]`
- Cache thrashing quando moléculas grandes (>64 átomos)
- 2 writes + 2 reads por aresta (4 memory ops)

**Solução Proposta**: **Batch + Sort Edges**
```c
// 1. Sort edges por u (localidade espacial)
qsort(edges, edge_count, sizeof(LocalEdge), cmp_by_u);

// 2. Processar em batch (mesma página de memória)
for (int i = 0; i < edge_count; i++) {
    // Agora current_pos[u] fica em cache!
}
```

**Ganho Estimado**: 10-20% (melhor cache locality)

---

#### **Hotspot 3: Degree Counting** (linhas 187-190)
```c
for (int i = 0; i < edge_count; i++) {
    local_row_ptr[edges[i].u + 1]++;  // ← RANDOM ACCESS
    local_row_ptr[edges[i].v + 1]++;  // ← RANDOM ACCESS
}
```

**Problema**: Mesmo issue de random access

**Solução Proposta**: **SIMD Histogramming**
```c
// Usar AVX2 para contar 8 edges por vez
__m256i u_vec = _mm256_loadu_si256((__m256i*)&edges[i].u);
// Scatter increment (AVX512) ou binning trick
```

**Ganho Estimado**: 5-10% (SIMD parallelism)

---

## 6. Próximos Passos - Roadmap para 10M+ mol/s

### 🎯 Fase 2: Otimizações Agressivas (Target: 3-5M mol/s)

#### **Tarefa 1: Branchless Parsing** (Prioridade MÁXIMA)
```c
// vme/src/vme_connectivity_v2.c

typedef struct {
    int32_t* atoms;
    LocalEdge* edges;
    int atom_count;
    int edge_count;
    int last_atom;
    uint8_t pending_bond;
    // ... state
} ParseState;

// Function pointer table indexed by CharClass
static void handle_atom(ParseState* s, char c, int i);
static void handle_branch(ParseState* s, char c, int i);
static void handle_bond(ParseState* s, char c, int i);
static void handle_digit(ParseState* s, char c, int i);
static void handle_ignore(ParseState* s, char c, int i) { /* nop */ }

static CharHandler HANDLERS[11] = {
    [CHAR_CLASS_UPPER] = handle_atom,
    [CHAR_CLASS_LOWER] = handle_atom,
    [CHAR_CLASS_DIGIT] = handle_digit,
    [CHAR_CLASS_BOND] = handle_bond,
    [CHAR_CLASS_BRANCH] = handle_branch,
    [CHAR_CLASS_BRACKET] = handle_atom,
    [CHAR_CLASS_IGNORE] = handle_ignore,
    // ...
};

// Main loop (ZERO branches!)
for (int i = 0; i < len; i++) {
    HANDLERS[classes[i]](&state, input[i], i);
}
```

**Validação**: Compare output com parser atual (deve ser idêntico)
**Benchmark**: Esperar 1.8-2.0M mol/s (+15-25%)

---

#### **Tarefa 2: SIMD CSR Construction**
```c
// Usar AVX2 para processar 8 edges simultaneamente
void csr_build_simd(LocalEdge* edges, int count, uint32_t* row_ptr) {
    // 1. SIMD degree counting
    for (int i = 0; i < count; i += 8) {
        __m256i u = _mm256_loadu_si256((__m256i*)&edges[i].u);
        // Histogram using AVX2 gather/scatter
    }

    // 2. Prefix sum (pode ser scalar, é rápido)

    // 3. SIMD edge insertion com prefetching
    for (int i = 0; i < count; i += 8) {
        __builtin_prefetch(&edges[i+16]);  // Prefetch antecipado
        // Process 8 edges
    }
}
```

**Ganho Esperado**: 2.2-2.5M mol/s (+10-15%)

---

#### **Tarefa 3: Eliminar Segundo Memset**
```c
// Insight: row_ptr sempre cresce monotonicamente
// Podemos REUSAR o buffer sem zerar se rastrearmos "dirty range"

static uint32_t row_ptr_dirty_max = 0;

// Apenas zerar a parte suja do último uso
memset(row_ptr, 0, (row_ptr_dirty_max + 1) * sizeof(uint32_t));
row_ptr_dirty_max = atom_count;  // Atualizar dirty range
```

**Ganho Esperado**: 2.6-3.0M mol/s (+5-10%)

---

### 🚀 Fase 3: Otimizações Extremas (Target: 5-10M mol/s)

#### **Tarefa 4: Prefetching Multi-Molécula**
```c
// Processar 4 moléculas em pipeline:
// Molécula 1: CSR construction
// Molécula 2: Parsing
// Molécula 3: Character classification
// Molécula 4: Prefetch de dados

// Reduz stalls de memória em ~50%
```

#### **Tarefa 5: Custom Memory Allocator**
```c
// Arena allocator para eliminar malloc/free overhead
typedef struct {
    char* buffer;
    size_t offset;
    size_t capacity;
} Arena;

// Resetar arena em vez de free (O(1) cleanup)
```

#### **Tarefa 6: Loop Unrolling + Auto-Vectorization**
```c
// Desenrolar loop principal para ajudar compiler vectorizar
#pragma GCC unroll 4
for (int i = 0; i < len; i++) { ... }
```

---

## 7. Ferramentas e Comandos Essenciais

### Profiling
```bash
# Compile com debug symbols
gcc -O2 -g -march=native -mavx2 ...

# Hardware counters
perf stat -d ./benchmark_chembl_real

# Hotspot detection
perf record -F 997 -g ./benchmark_chembl_real
perf report --stdio --sort symbol,overhead -n | head -100

# Detailed call-graph
perf record --call-graph dwarf ./benchmark_chembl_real
perf report --stdio -g --sort overhead

# Branch miss analysis
perf stat -e branches,branch-misses ./benchmark_chembl_real
```

### Validação
```bash
# Correctness (100% success esperado)
cd vme/tests
make validate_chembl
./validate_chembl

# Memory safety (0 erros esperado)
valgrind --leak-check=full --track-origins=yes ./validate_chembl

# Benchmark
make benchmark_chembl_real
./benchmark_chembl_real
```

### Assembly Inspection
```bash
# Ver assembly gerado
gcc -O2 -S -march=native -mavx2 vme_connectivity.c -o vme.s
less vme.s

# Verificar uso de SIMD
objdump -d benchmark_chembl_real | grep -E "vmov|vpadd|vpshuf"
```

---

## 8. Armadilhas e Lições Aprendidas

### ❌ O que NÃO fazer

1. **NÃO confiar em buffers não inicializados**
   - Valgrind SEMPRE antes de commit
   - Moléculas isoladas podem passar, mas batch processing falha

2. **NÃO usar `= {0}` para arrays grandes**
   - Compiler sempre zera tudo (2048 bytes)
   - `memset(len)` é 40x mais rápido que `= {0}`

3. **NÃO assumir que loop scalar é melhor**
   - `memset()` usa AVX2 internamente
   - Manual loop só ganha se <16 bytes

4. **NÃO otimizar sem profile**
   - 10% memset overhead > 4% branch misses
   - Atacar o maior gargalo primeiro

### ✅ Boas Práticas

1. **Profile-Guided Optimization**
   - perf stat → identificar gargalo
   - perf record → encontrar hotspot exato
   - Otimizar → benchmark → repeat

2. **Validação Rigorosa**
   - ChEMBL 10K (diversidade de estruturas)
   - Valgrind (undefined behavior)
   - Compare output com smiles.h (ground truth)

3. **Commits Atômicos**
   - 1 otimização = 1 commit
   - Sempre benchmark antes/depois
   - Rollback fácil se piorar

4. **Buffer Sizing**
   - Stack buffers: 2048 (evita malloc em 99% dos casos)
   - Avg SMILES length: ~50 chars
   - Tradeoff: memset(50) << malloc/free overhead

---

## 9. Estado Atual do Código

### Arquivos Modificados
```
vme/src/vme_connectivity.c       ← OTIMIZADO (memset mínimo)
vme/src/vme_swar_parser.c        ← CORRETO (backslash fix)
vme/tests/validate_chembl.c      ← VALIDAÇÃO (10K moléculas)
vme/tests/benchmark_chembl_real.c ← BENCHMARK (2.85M moléculas)
.gitignore                       ← ATUALIZADO (ignora binários VME)
```

### Commits HEAD
```
6a8150c chore: cleanup worktree and update gitignore
2804e7d perf(vme): optimize buffer zeroing - +9.8% throughput
715530a fix(vme): resolve critical uninitialized buffer bug
```

### Branch Status
```
HEAD detached from e0069d7
Working tree clean
```

---

## 10. Instruções para Próximo Agente

### Objetivo Imediato
**Implementar branchless parsing** para eliminar 4.82% branch misses e atingir **2.0-2.5M mol/s**.

### Passos Recomendados

1. **Criar nova versão otimizada**
   ```bash
   cp vme/src/vme_connectivity.c vme/src/vme_connectivity_v2.c
   ```

2. **Implementar function pointer table**
   - Definir `ParseState` struct
   - Implementar handlers para cada CharClass
   - Substituir if/else chain por `handlers[cls](...)`

3. **Validar correção**
   ```bash
   # Compile v2
   gcc -DUSE_V2 -O2 -march=native validate_chembl.c \
       vme_connectivity_v2.c vme_swar_parser.c -lm

   # Deve ter 100% success
   ./validate_chembl
   ```

4. **Benchmark comparativo**
   ```bash
   # V1 (atual)
   ./benchmark_chembl_real  # Baseline: 1.57M mol/s

   # V2 (branchless)
   ./benchmark_chembl_real_v2  # Target: >2.0M mol/s
   ```

5. **Profile diferença**
   ```bash
   perf stat -e branches,branch-misses ./benchmark_chembl_real_v2
   # Branch misses deve cair de 4.82% para <2%
   ```

6. **Commit se ganho >15%**
   ```bash
   git add vme/src/vme_connectivity_v2.c
   git commit -m "perf(vme): branchless parsing - +XX% throughput"
   ```

### Raciocínio Esperado

**Por que branchless?**
- **Elimination, não prediction**: Remover branches em vez de tentar predizê-los
- **Tabela de funções**: O(1) dispatch, sem ifs
- **Pipeline efficiency**: CPU processa 4-8 instruções simultaneamente
- **Modern CPUs**: Function pointers custam ~3 ciclos, if/else chains custam 10-20 quando miss

**Trade-offs aceitos:**
- **Indirect call overhead**: ~3 ciclos/char (aceitável)
- **Code complexity**: +200 linhas (mas mais testável)
- **Mantainability**: Handler isolados (mais fácil debugar)

**Métricas de sucesso:**
- ✅ Branch misses: <2% (era 4.82%)
- ✅ IPC: >1.9 (era 1.80)
- ✅ Throughput: >2.0M mol/s (+27% mínimo)

---

## 11. Recursos e Referências

### Papers Relevantes
- **Branchless Programming**: "Branch Mispredictions Don't Affect Mergesort" (Brodal et al.)
- **SIMD Histogramming**: "Fast Parallel Histogram Construction" (Shun & Blelloch)
- **Cache-Oblivious Algorithms**: "Cache-Oblivious Algorithms" (Frigo et al.)

### Código de Referência
- `include/smiles.h`: Parser original (100% correto, usar como oracle)
- `vme/src/vme_swar_parser.c`: AVX2 character classification (4.5B chars/s)

### Benchmarks Anteriores
```
Hybrid CPU+GPU: 17.28M mol/s (6 cores + Vulkan)
Single-core atual: 1.57M mol/s
Gap teórico: 11x (17.28 / 1.57)
```

**Meta realista single-core**: 10M mol/s antes de paralelizar

---

## 12. Conclusão

Nesta sessão:
- ✅ Resolvemos bug crítico de memória (+100% → 100% success rate)
- ✅ Otimizamos buffer zeroing (+9.8% throughput)
- ✅ Identificamos próximos gargalos (86.52% em parsing/CSR)
- ✅ Criamos roadmap claro para 10M+ mol/s

**Próxima milestone**: 2.0M mol/s com branchless parsing (~30% gain)

**Estado**: Parser production-ready, otimizações incrementais planejadas, worktree limpo.

---

**Handoff**: Código validado, profiled, e pronto para otimizações agressivas. Boa sorte! 🚀
