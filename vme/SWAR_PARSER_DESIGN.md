# SWAR Full Parser Design Document

**Objetivo**: Parser SMILES completo usando SIMD que gera atoms + CSR connectivity em single-pass.

**Performance Target**: 5-10M mol/s (100x melhor que RDKit, manutenção de 30-50% da velocidade do parser simples)

---

## Análise do Parser Existente

### Arquitetura Atual (smiles.h)

```
Input String
    ↓
Tokenizer (DFA) → Stream de Tokens
    ↓
Parser (State Machine) → Edge List
    ↓
CSR Builder → SmilesGraph
```

**Tokenizer**: Identifica tipos de tokens (ATOM, BOND, BRANCH, RING, etc.)
**Parser**: Mantém estado (branch_stack, rings[], last_atom, pending_bond)
**CSR Builder**: Converte edge list para formato CSR

### Estados do Parser

```c
typedef struct ParserState {
    SmilesAtom* atoms;           // Dynamic array de átomos
    Edge* edges;                 // Edge list temporária
    int* branch_stack;           // Stack para tracking de ()
    RingClosure rings[100];      // Estado de anéis 0-99
    int last_atom;               // Último átomo processado
    SmilesBondType pending_bond; // Tipo de bond para próxima conexão
    int num_atoms, num_edges;
} ParserState;
```

---

## Design do SWAR Parser

### Princípios de Design

1. **Single-Pass**: Processar string uma única vez
2. **SIMD Where Possible**: Usar AVX2 para classificação de caracteres e scanning
3. **Scalar Where Necessary**: Branch/ring logic permanece scalar (complexidade > ganho SIMD)
4. **Zero-Copy**: Nenhuma alocação intermediária, write direto nos buffers de saída
5. **Streaming**: Processar batches de moléculas sem buffer global

### Fases do Pipeline

```
┌─────────────────────────────────────────────────┐
│  Phase 1: Character Classification (SIMD)      │
│  Input: Raw byte stream                         │
│  Output: Character classes (8 bits → 4 bits)   │
│  Technique: AVX2 lookup table (2 passes)        │
└─────────────────────────────────────────────────┘
               ↓
┌─────────────────────────────────────────────────┐
│  Phase 2: Token Scanning (SIMD + Scalar)       │
│  - Find atoms: [A-Z], [a-z], [Bracket]         │
│  - Find structure: (), 0-9, %, bonds           │
│  Technique: Parallel bit-scanning               │
└─────────────────────────────────────────────────┘
               ↓
┌─────────────────────────────────────────────────┐
│  Phase 3: Graph Construction (Scalar)          │
│  - Maintain branch_stack, rings[]              │
│  - Build edge list incrementally               │
│  - Write atoms[] and edges[] directly          │
└─────────────────────────────────────────────────┘
               ↓
┌─────────────────────────────────────────────────┐
│  Phase 4: CSR Finalization (SIMD)              │
│  - Parallel degree counting                    │
│  - Prefix sum for row_ptr                      │
│  - Scatter col_idx into position               │
└─────────────────────────────────────────────────┘
```

---

## Character Classification (Phase 1)

### Classes de Caracteres

```c
typedef enum {
    CHAR_CLASS_UPPER    = 0,  // A-Z (organic atoms, start of Cl/Br)
    CHAR_CLASS_LOWER    = 1,  // a-z (aromatic atoms)
    CHAR_CLASS_DIGIT    = 2,  // 0-9 (ring closures)
    CHAR_CLASS_BOND     = 3,  // -=#:
    CHAR_CLASS_BRANCH   = 4,  // ()
    CHAR_CLASS_SLASH    = 5,  // /\ (stereochemistry)
    CHAR_CLASS_BRACKET  = 6,  // []
    CHAR_CLASS_PERCENT  = 7,  // %
    CHAR_CLASS_DOT      = 8,  // . (disconnected)
    CHAR_CLASS_TERM     = 9,  // \n\0 (terminators)
    CHAR_CLASS_IGNORE   = 10, // whitespace, invalid
} CharClass;
```

### SIMD Lookup Table (AVX2)

```c
// Parallel table lookup: 32 bytes → 32 nibbles (4 bits each)
// usando _mm256_shuffle_epi8 com 2 passes (high/low nibbles)

static const uint8_t CHAR_CLASS_LUT_LOW[16] __attribute__((aligned(16))) = {
    [0x0] = CHAR_CLASS_TERM,     // \0
    [0xA] = CHAR_CLASS_TERM,     // \n
    [0xD] = CHAR_CLASS_IGNORE,   // \r
    // ... resto dos caracteres
};

static const uint8_t CHAR_CLASS_LUT_HIGH[16] __attribute__((aligned(16))) = {
    [0x2] = CHAR_CLASS_PERCENT,  // % (0x25)
    [0x2] |= CHAR_CLASS_BRANCH,  // ( (0x28), ) (0x29)
    [0x2] |= CHAR_CLASS_BOND,    // - (0x2D)
    [0x3] = CHAR_CLASS_DIGIT,    // 0-9 (0x30-0x39)
    [0x3] |= CHAR_CLASS_BOND,    // : (0x3A), = (0x3D)
    [0x4 ... 0x5] = CHAR_CLASS_UPPER, // A-Z
    [0x5] |= CHAR_CLASS_BRACKET, // [ (0x5B), ] (0x5D)
    [0x6 ... 0x7] = CHAR_CLASS_LOWER, // a-z
    // ...
};

__m256i classify_chars_avx2(const uint8_t* input) {
    __m256i chunk = _mm256_loadu_si256((__m256i*)input);

    // Split into high/low nibbles
    __m256i low_nibbles = _mm256_and_si256(chunk, _mm256_set1_epi8(0x0F));
    __m256i high_nibbles = _mm256_srli_epi8(chunk, 4);

    // Lookup classes
    __m256i lut_low = _mm256_broadcastsi128_si256(_mm_load_si128((__m128i*)CHAR_CLASS_LUT_LOW));
    __m256i lut_high = _mm256_broadcastsi128_si256(_mm_load_si128((__m128i*)CHAR_CLASS_LUT_HIGH));

    __m256i classes_low = _mm256_shuffle_epi8(lut_low, low_nibbles);
    __m256i classes_high = _mm256_shuffle_epi8(lut_high, high_nibbles);

    // Combine (bitwise OR para multi-class chars)
    return _mm256_or_si256(classes_low, classes_high);
}
```

---

## Token Scanning (Phase 2)

### SIMD Atom Detection

```c
// Find all atom characters in 32-byte chunk
uint32_t find_atoms_mask(const uint8_t* classes) {
    __m256i class_vec = _mm256_loadu_si256((__m256i*)classes);
    __m256i upper_mask = _mm256_cmpeq_epi8(class_vec, _mm256_set1_epi8(CHAR_CLASS_UPPER));
    __m256i lower_mask = _mm256_cmpeq_epi8(class_vec, _mm256_set1_epi8(CHAR_CLASS_LOWER));
    __m256i atom_mask = _mm256_or_si256(upper_mask, lower_mask);
    return _mm256_movemask_epi8(atom_mask);
}

// Find structural characters
uint32_t find_structure_mask(const uint8_t* classes) {
    __m256i class_vec = _mm256_loadu_si256((__m256i*)classes);
    __m256i branch_mask = _mm256_cmpeq_epi8(class_vec, _mm256_set1_epi8(CHAR_CLASS_BRANCH));
    __m256i digit_mask = _mm256_cmpeq_epi8(class_vec, _mm256_set1_epi8(CHAR_CLASS_DIGIT));
    __m256i percent_mask = _mm256_cmpeq_epi8(class_vec, _mm256_set1_epi8(CHAR_CLASS_PERCENT));
    return _mm256_movemask_epi8(_mm256_or_si256(_mm256_or_si256(branch_mask, digit_mask), percent_mask));
}
```

### Bit-Scanning for Tokens

```c
// Processar atoms e structure em paralelo usando bit-scanning
while (ptr < end) {
    // Classificar 32 bytes
    __m256i classes = classify_chars_avx2(ptr);

    // Extrair máscaras
    uint32_t atom_mask = find_atoms_mask((uint8_t*)&classes);
    uint32_t struct_mask = find_structure_mask((uint8_t*)&classes);

    // Processar atoms primeiro (ordem é importante)
    while (atom_mask) {
        int pos = __builtin_ctz(atom_mask);
        // Scalar processing: parse atom at ptr[pos]
        // - Check for two-char (Cl, Br)
        // - Check for bracket [...]
        // - Add atom to graph
        atom_mask &= atom_mask - 1; // Clear bit
    }

    // Processar estrutura (branches, rings)
    while (struct_mask) {
        int pos = __builtin_ctz(struct_mask);
        char c = ptr[pos];
        if (c == '(') push_branch_stack(current_atom);
        else if (c == ')') pop_branch_stack();
        else if (isdigit(c) || c == '%') handle_ring_closure();
        struct_mask &= struct_mask - 1;
    }

    ptr += 32;
}
```

---

## Graph Construction (Phase 3)

### Estruturas de Dados

```c
typedef struct {
    // Output buffers (pre-allocated, caller-owned)
    int32_t* atoms;          // [max_atoms]
    uint32_t* row_ptr;       // [max_atoms + 1]
    uint32_t* col_idx;       // [max_edges]
    uint8_t* bond_types;     // [max_edges]

    // Temporary edge list (stack-allocated for small molecules)
    Edge local_edges[4096];  // ~1000 atoms × 4 avg degree
    int edge_count;

    // Parser state
    int branch_stack[64];
    int branch_sp;
    int rings[100];          // -1 = unused, >=0 = atom_idx
    int last_atom;
    SmilesBondType pending_bond;

    // Counters
    int atom_count;
    int base_atom_offset;
    int base_edge_offset;
} SwarParserState;
```

### Atom Processing (Scalar)

```c
static inline int process_atom(
    SwarParserState* state,
    const char* ptr,
    CharClass class,
    int* bytes_consumed
) {
    SmilesAtomType type = SMILES_ATOM_UNKNOWN;
    bool is_aromatic = (class == CHAR_CLASS_LOWER);

    if (*ptr == '[') {
        // Bracket atom: find matching ]
        const char* end = strchr(ptr, ']');
        if (!end) return -1; // Error

        // Parse bracket content (reuse existing logic from smiles.h)
        int charge = 0, h_count = 0;
        uint8_t isotope = 0;
        SmilesStereo stereo = SMILES_STEREO_NONE;

        if (!parse_bracket_atom_content(ptr + 1, end - ptr - 1,
                                        &type, &charge, &h_count,
                                        &stereo, &isotope, &is_aromatic)) {
            return -1;
        }

        *bytes_consumed = end - ptr + 1;
    } else {
        // Organic atom
        type = ATOM_LUT[*ptr]; // Lookup table

        // Check for two-char (Cl, Br)
        if (*ptr == 'C' && *(ptr+1) == 'l') {
            type = SMILES_ATOM_Cl;
            *bytes_consumed = 2;
        } else if (*ptr == 'B' && *(ptr+1) == 'r') {
            type = SMILES_ATOM_Br;
            *bytes_consumed = 2;
        } else {
            *bytes_consumed = 1;
        }
    }

    // Add atom to output buffer
    int atom_idx = state->atom_count++;
    state->atoms[state->base_atom_offset + atom_idx] = type;

    // Connect to previous atom
    if (state->last_atom != -1) {
        int from = (state->branch_sp > 0) ? state->branch_stack[state->branch_sp - 1] : state->last_atom;
        add_edge(state, from, atom_idx, state->pending_bond);
        add_edge(state, atom_idx, from, state->pending_bond); // Bidirectional
    }

    state->last_atom = atom_idx;
    state->pending_bond = is_aromatic ? SMILES_BOND_AROMATIC : SMILES_BOND_SINGLE;

    return atom_idx;
}
```

---

## CSR Finalization (Phase 4)

### Parallel Degree Counting (SIMD)

```c
// Contar graus usando histogram paralelo
void count_degrees_avx2(const Edge* edges, int num_edges, uint32_t* degrees, int num_atoms) {
    memset(degrees, 0, num_atoms * sizeof(uint32_t));

    // Processar edges em batches de 32
    for (int i = 0; i + 8 <= num_edges; i += 8) {
        // Load 8 edges (16 uint32_t)
        __m256i u_vec = _mm256_loadu_si256((__m256i*)&edges[i].u);

        // Scalar increment (gather/scatter em AVX2 é lento, melhor scalar)
        for (int j = 0; j < 8; j++) {
            degrees[edges[i+j].u]++;
        }
    }

    // Tail
    for (int i = (num_edges & ~7); i < num_edges; i++) {
        degrees[edges[i].u]++;
    }
}
```

### Prefix Sum for row_ptr (SIMD)

```c
// Parallel prefix sum usando scan paralelo
void prefix_sum_avx2(uint32_t* arr, int n) {
    // Implementação simplificada: scan paralelo em blocos de 8
    // Para moléculas pequenas (<1000 atoms), scalar é suficiente

    uint32_t sum = 0;
    for (int i = 0; i < n; i++) {
        uint32_t temp = arr[i];
        arr[i] = sum;
        sum += temp;
    }
    arr[n] = sum; // Last element = total
}
```

---

## API Pública

```c
/**
 * @brief Parser SWAR completo: parsing + connectivity em single-pass
 *
 * @param input Ponteiro para string SMILES
 * @param end_ptr Ponteiro para fim do buffer (para batch processing)
 * @param out_atoms Buffer para atom types (size: max_atoms)
 * @param out_row_ptr Buffer para CSR row pointers (size: max_atoms + 1)
 * @param out_col_idx Buffer para CSR column indices (size: max_edges)
 * @param out_bond_types Buffer para bond types (size: max_edges)
 * @param meta Metadata da molécula (output)
 * @param base_atom_offset Offset para escrita em batch global
 * @param base_edge_offset Offset para edges em batch global
 * @param max_atoms Capacidade do buffer de átomos
 * @param max_edges Capacidade do buffer de edges
 *
 * @return Ponteiro para próxima molécula (após \n) ou NULL em caso de erro
 *
 * @complexity O(n) onde n = length(input)
 * @performance Target: 5-10M mol/s (AVX2, single-thread)
 */
const char* vme_swar_parse_full(
    const char* restrict input,
    const char* restrict end_ptr,
    int32_t* restrict out_atoms,
    uint32_t* restrict out_row_ptr,
    uint32_t* restrict out_col_idx,
    uint8_t* restrict out_bond_types,
    VmeMoleculeMeta* restrict meta,
    int base_atom_offset,
    int base_edge_offset,
    int max_atoms,
    int max_edges
);
```

---

## Estratégia de Implementação

### Fase 1: Proof of Concept (2-3 dias)
1. Implementar character classification (SIMD)
2. Implementar atom scanning (SIMD + scalar)
3. Validar corretude em 100 moléculas de teste
4. Comparar output com parser existente (smiles.h)

### Fase 2: Graph Construction (2-3 dias)
1. Implementar branch_stack e rings[] logic
2. Construir edge list incrementalmente
3. Validar CSR output (row_ptr, col_idx, bond_types)
4. Testar em ChEMBL subset (10K moléculas)

### Fase 3: Otimização e Benchmark (1-2 dias)
1. Otimizar hot paths (profiling com perf)
2. Ajustar buffer sizes e prefetching
3. Benchmark full pipeline: parsing + connectivity
4. Comparar com baseline (RDKit, CDK)

### Fase 4: Integração com VME (1 dia)
1. Modificar benchmark_hybrid_full.c para usar novo parser
2. Integrar com Vulkan bridge
3. End-to-end test: Parse → GPU → GNN

---

## Riscos e Mitigações

### Risco 1: SIMD Overhead > Benefício
**Sintoma**: Parser SIMD mais lento que scalar simples para moléculas pequenas

**Mitigação**:
- Usar SIMD apenas para chunks >32 bytes
- Fallback para scalar em tail (<32 bytes)
- Threshold adaptativo baseado em profiling

### Risco 2: Branch/Ring Logic Complexidade
**Sintoma**: Bugs sutis em parsing de estruturas complexas (fused rings, deep branching)

**Mitigação**:
- Reutilizar lógica testada do parser existente (smiles.h)
- Extensive unit testing (>1000 casos de teste)
- Validação contra ground truth (RDKit)

### Risco 3: Buffer Overflow em Moléculas Grandes
**Sintoma**: Segfault ou corrupção de memória em peptídeos/polímeros

**Mitigação**:
- Bounds checking rigoroso
- Retornar erro se max_atoms ou max_edges excedido
- Documentar limitações (ex: max 10K átomos/molécula)

---

## Performance Targets

| Métrica | Target | Baseline (RDKit) | Speedup |
|---------|--------|------------------|---------|
| Parsing only | 10-15M mol/s | 500K mol/s | 20-30x |
| Parsing + Connectivity | 5-10M mol/s | 100K mol/s | 50-100x |
| Memory per molecule | <1KB | ~10KB | 10x |
| Latency (single mol) | <100ns | ~10μs | 100x |

---

## Próximos Passos

1. **Implementar PoC** (vme/src/vme_swar_parse_full.c)
2. **Criar unit tests** (vme/tests/test_swar_parser.c)
3. **Benchmark** (vme/tests/benchmark_swar_parser.c)
4. **Integrar com VME** (modificar benchmark_hybrid_full.c)

---

**Última Atualização**: 2026-01-17
**Status**: Design Aprovado, Pronto para Implementação
**Estimativa**: 6-8 dias de desenvolvimento
