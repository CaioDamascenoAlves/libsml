# Claude Code Linux Session - Handoff Prompt

## Quick Start Instructions

Copy and paste this to Claude Code when starting the Linux session:

---

## Project Context

Estou continuando o desenvolvimento do **libsml**, um parser SMILES de alta performance implementado em C99. A sessão anterior foi no Windows e encontramos problemas de variância de timing (±30%). Mudei para Linux para ter benchmarks precisos e atingir a meta de **1M mol/s**.

### Status Atual do Projeto

**Repositório:** `libsml` (já clonado)
**Branch:** `master`
**Linguagem:** C99 ANSI (header-only library, estilo stb)

**Arquivos principais:**
- `include/smiles.h` - Implementação completa (~600 linhas)
- `tests/test_main.c` - 22 testes unitários (100% passing)
- `tests/benchmark_tox21.c` - Benchmark com dataset real (7831 moléculas)
- `tests/benchmark_canonicalization.c` - Benchmark de canonicalização

### Performance Alcançada (Windows)

| Versão | Throughput | Speedup |
|--------|-----------|---------|
| Baseline (-O2) | 206-435k mol/s | 1.0× |
| + Lookup tables + -O3 -march=native | 559k mol/s | 2.7× |
| + Arena allocation + Morgan ping-pong | **602k mol/s** | **2.9×** |
| **Meta de projeto** | **1M mol/s** | **4.9×** |

**Gap atual:** 1.66× (precisamos de 66% a mais de performance)

### Otimizações Já Implementadas

✅ **Item 1-4: Features Básicas**
- Tokenizer DFA zero-copy
- Parser com CSR graph construction
- Canonicalização com algoritmo de Morgan
- Benchmark com Tox21 dataset (100% success rate)

✅ **Item 5.1: Morgan Loop Optimization**
- Ping-pong buffers (2 malloc em vez de 20)
- Redução de 6× em operações de memória

✅ **Item 5.2: Arena Allocation**
- Grafo completo em bloco único (1 malloc em vez de 5)
- Ganho: 7.7% (559k → 602k mol/s)

⏸️ **Item 5.3: SIMD / Otimizações Finais** ← VOCÊ ESTÁ AQUI

### Problema Identificado no Windows

Windows `clock()` tem:
- Alta variância (±30%: 230k-313k mol/s em runs consecutivas)
- Baixa precisão temporal
- Interferência de OS scheduler e CPU frequency scaling

**Solução:** Migrar para Linux para benchmarks precisos.

---

## Tarefas Imediatas no Linux

### 1. Verificar Ambiente

```bash
# Checar compilador GCC
gcc --version  # Esperado: GCC 9+

# Checar CPU features
lscpu | grep -E "Model name|Flags"  # Confirmar AVX2 disponível

# Instalar ferramentas se necessário
sudo apt-get update
sudo apt-get install build-essential linux-tools-generic valgrind
```

### 2. Baixar Dataset Tox21

```bash
cd tests/datasets

# Opção 1: DeepChem (recomendado)
wget https://deepchemdata.s3-us-west-1.amazonaws.com/datasets/tox21.csv.gz
gunzip tox21.csv.gz
mv tox21.csv tox21_smiles.csv

# Opção 2: Se o link acima falhar, use Zenodo
# https://zenodo.org/record/3540423
```

### 3. Compilar e Testar Corretude

```bash
# Rodar testes unitários
gcc -std=c99 -O3 -march=native -o tests/test_main tests/test_main.c
./tests/test_main
# Esperado: "All tests passed!" (22/22)
```

### 4. Estabelecer Baseline de Performance

```bash
# Configurar CPU para performance mode
sudo cpupower frequency-set -g performance

# Compilar benchmark com flags atuais
gcc -std=c99 -O3 -march=native \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c

# Rodar 5 vezes para estabilizar
for i in {1..5}; do
    echo "=== Run $i ==="
    ./tests/benchmark_tox21 | grep "Throughput:"
done

# Calcular média e variância
# Esperado: ~600k mol/s com variância <5% (muito melhor que Windows!)
```

### 5. Tentar Flags Agressivas

```bash
# Teste 1: Auto-vectorization
gcc -std=c99 -O3 -march=native -mtune=native \
    -ftree-vectorize -ffast-math -funroll-loops \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c
./tests/benchmark_tox21

# Teste 2: Link-Time Optimization
gcc -std=c99 -O3 -march=native -flto \
    -ftree-vectorize -ffast-math \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c
./tests/benchmark_tox21

# Teste 3: Ofast (mais agressivo)
gcc -std=c99 -Ofast -march=native -flto \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c
./tests/benchmark_tox21

# Documentar qual configuração dá melhor resultado
```

### 6. Profile com perf (se necessário)

Se ainda não atingir 1M mol/s:

```bash
# Compilar com símbolos de debug mantendo otimizações
gcc -std=c99 -O3 -march=native -g \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c

# Profile
perf record -g ./tests/benchmark_tox21
perf report

# Identificar hot spots:
# - Tokenizer?
# - Parser?
# - Construção CSR?
# - Alocação de memória?
```

### 7. Implementar SIMD (se necessário)

Se profiling mostrar que tokenizer é gargalo:

```bash
# Adicionar AVX2 para batch character classification
# Ver seção "SIMD Implementation" abaixo
```

---

## Estratégia de Otimização

### Ordem de Prioridade

1. **Flags de compilador** (5 min, ganho potencial: 10-30%)
   - Já tentamos no Windows, mas Linux pode ter resultados diferentes
   - Testar: `-ftree-vectorize`, `-ffast-math`, `-flto`, `-Ofast`

2. **Profile-Guided Optimization** (15 min, ganho: 5-15%)
   ```bash
   # Pass 1: gerar profile
   gcc -std=c99 -O3 -march=native -fprofile-generate \
       -o bench tests/benchmark_tox21.c
   ./bench  # Roda pra coletar dados

   # Pass 2: usar profile
   gcc -std=c99 -O3 -march=native -fprofile-use \
       -ftree-vectorize -o bench tests/benchmark_tox21.c
   ./bench
   ```

3. **Micro-otimizações** (30 min, ganho: 5-10%)
   - Eliminar `isdigit()` com lookup table
   - Force inline em funções hot
   - Reordenar branches (hot paths primeiro)

4. **SIMD manual** (4-6 horas, ganho: 30-60%)
   - Apenas se outras opções não atingirem meta
   - AVX2 intrinsics para character classification
   - Batch processing de tokens

### Meta de Decisão

- **Se atingir 1M mol/s:** Commitar, documentar, seguir para features químicas
- **Se ficar >900k mol/s:** Considerar "bom o suficiente", documentar como "95% da meta"
- **Se <800k mol/s:** Implementar SIMD

---

## SIMD Implementation Plan (se necessário)

### Preprocessing com AVX2

```c
#include <immintrin.h>

// Batch character classification
static inline void classify_chars_simd(const char* input, int len, uint8_t* types) {
    for (int i = 0; i < len; i += 32) {
        __m256i chars = _mm256_loadu_si256((__m256i*)(input + i));

        // Check if organic atoms (C, N, O, S, P)
        __m256i is_C = _mm256_cmpeq_epi8(chars, _mm256_set1_epi8('C'));
        __m256i is_N = _mm256_cmpeq_epi8(chars, _mm256_set1_epi8('N'));
        // ... combine masks ...

        _mm256_storeu_si256((__m256i*)(types + i), result);
    }
}
```

### CPU Feature Detection

```c
#include <cpuid.h>

static inline int has_avx2() {
    unsigned int eax, ebx, ecx, edx;
    if (__get_cpuid(7, &eax, &ebx, &ecx, &edx)) {
        return (ebx & bit_AVX2) != 0;
    }
    return 0;
}

// Use SIMD path if available
if (has_avx2()) {
    tokenize_simd(input);
} else {
    tokenize_scalar(input);  // Fallback
}
```

---

## Métricas de Sucesso

### Critérios de Aceitação

✅ **Throughput:** ≥1M mol/s (ou ≥900k se com análise justificada)
✅ **Corretude:** 22/22 testes passando, 100% success no Tox21
✅ **Estabilidade:** Variância <5% entre runs consecutivas
✅ **Reprodutibilidade:** Resultados consistentes com CPU em performance mode

### Documentação Necessária

Ao atingir meta, documentar:
1. Flags de compilador finais usadas
2. Throughput medido (média de 5+ runs)
3. Speedup total vs baseline original
4. Comparação com RDKit (4-40× mais rápido)
5. Análise de porque atingimos/não-atingimos 1M exato

---

## Próximos Passos Após Atingir Meta

1. **Features Químicas:**
   - Validação de valência
   - Detecção de aromaticidade (Hückel)
   - Ring perception
   - Estereoquímica semântica

2. **Papers Acadêmicos:**
   - Finalizar artigo SBC
   - Completar tese (metodologia + resultados)

3. **Documentação:**
   - Gerar docs com Doxygen
   - VitePress site
   - Exemplos de uso

---

## Comandos Úteis de Referência

```bash
# Ver todos os commits recentes
git log --oneline -10

# Status do projeto
ls -lh include/ tests/

# Limpar binários
rm -f tests/*.o tests/test_main tests/bench*

# Restaurar CPU governor
sudo cpupower frequency-set -g powersave

# Ver tamanho do executável
ls -lh tests/benchmark_tox21
size tests/benchmark_tox21  # Ver segmentos text/data/bss
```

---

## Resumo Executivo

**OBJETIVO:** Atingir 1M mol/s no Linux com benchmarks precisos.

**PONTO DE PARTIDA:** 602k mol/s (Windows, com variância alta).

**ESTRATÉGIA:**
1. Validar baseline no Linux (esperado: resultados mais estáveis)
2. Testar flags agressivas de compilador
3. Profile se necessário
4. SIMD apenas como último recurso

**EXPECTATIVA:** Com melhor timing do Linux + flags otimizadas, devemos alcançar 800k-1M mol/s sem SIMD manual.

**BOM TRABALHO E BOA SORTE! 🚀**
