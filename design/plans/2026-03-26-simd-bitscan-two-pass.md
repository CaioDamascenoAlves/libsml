# SIMD Bit-Scan Two-Pass Pipeline Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the scalar character-by-character loop in `vme_connectivity.c` with a two-pass SIMD bit-scanning pipeline that skips irrelevant characters, targeting >12M mol/s single-thread.

**Architecture:** Pass 1 generates per-chunk (32-byte) bitmasks via AVX2 `movemask`, classifying positions into atom/structure/skip categories. Pass 2 consumes bitmasks sequentially using `__builtin_ctz` to jump directly to relevant positions, preserving the existing sequential state machine (branch stack, ring closures, last_atom) unchanged.

**Tech Stack:** C99, AVX2 intrinsics (`immintrin.h`), existing `classify_chars_avx2()`, GCC `__builtin_ctz`/`__builtin_popcount`

---

## File Structure

| File | Role | Action |
|------|------|--------|
| `vme/include/vme_swar_parser.h` | Add bitmask generation function declaration | Modify |
| `vme/src/vme_swar_parser.c` | Add `generate_chunk_masks()` function | Modify |
| `vme/src/vme_connectivity.c` | Replace main loop with two-pass pipeline | Modify |
| `vme/tests/test_bitscan.c` | Unit tests for bitmask generation + connectivity | Create |
| `vme/tests/Makefile` | Add test_bitscan build target | Modify |

---

### Task 1: Bitmask Generation Function (Pass 1)

**Files:**
- Create: `vme/tests/test_bitscan.c`
- Modify: `vme/include/vme_swar_parser.h`
- Modify: `vme/src/vme_swar_parser.c`
- Modify: `vme/tests/Makefile`

- [ ] **Step 1: Write failing test for `generate_chunk_masks()`**

```c
// vme/tests/test_bitscan.c
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../include/vme_swar_parser.h"

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT_EQ(a, b, msg) do { \
    tests_total++; \
    if ((a) == (b)) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s: got 0x%08X, expected 0x%08X\n", msg, (unsigned)(a), (unsigned)(b)); } \
} while(0)

void test_bitmask_simple_atoms() {
    printf("\n--- Bitmask: Simple Atoms ---\n");
    // "CCO" + 29 padding zeros = 32 bytes
    char input[33] = "CCO";
    memset(input + 3, 0, 29);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 3, &atom_mask, &struct_mask);

    // Bits 0,1,2 should be set (C at 0, C at 1, O at 2 are atoms)
    ASSERT_EQ(atom_mask, 0x07, "CCO atom_mask = 0b111");
    ASSERT_EQ(struct_mask, 0x00, "CCO struct_mask = 0");
}

void test_bitmask_with_branches() {
    printf("\n--- Bitmask: With Branches ---\n");
    // "CC(C)C" = positions 0,1,2,3,4,5
    // atoms: C(0), C(1), C(3), C(5) -> bits 0,1,3,5 = 0b101011 = 0x2B
    // struct: ((2), )(4)            -> bits 2,4     = 0b10100  = 0x14
    char input[33] = "CC(C)C";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x2B, "CC(C)C atom_mask");
    ASSERT_EQ(struct_mask, 0x14, "CC(C)C struct_mask");
}

void test_bitmask_with_rings() {
    printf("\n--- Bitmask: With Rings ---\n");
    // "C1CCC1" = positions 0,1,2,3,4,5
    // atoms: C(0), C(2), C(3), C(4) -> bits 0,2,3,4 = 0x1D
    // struct: 1(1), 1(5)            -> bits 1,5     = 0x22
    char input[33] = "C1CCC1";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x1D, "C1CCC1 atom_mask");
    ASSERT_EQ(struct_mask, 0x22, "C1CCC1 struct_mask");
}

void test_bitmask_with_bonds() {
    printf("\n--- Bitmask: With Bonds ---\n");
    // "C=CC#C" = positions 0,1,2,3,4,5
    // atoms: C(0), C(2), C(3), C(5)  -> 0x2D
    // struct: =(1), #(4)             -> 0x12
    char input[33] = "C=CC#C";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x2D, "C=CC#C atom_mask");
    ASSERT_EQ(struct_mask, 0x12, "C=CC#C struct_mask");
}

void test_bitmask_aromatic() {
    printf("\n--- Bitmask: Aromatic ---\n");
    // "c1ccccc1" = 8 chars
    // atoms: c(0),c(2),c(3),c(4),c(5),c(6) -> bits 0,2,3,4,5,6 = 0x7D
    // struct: 1(1), 1(7) -> 0x82
    char input[33] = "c1ccccc1";
    memset(input + 8, 0, 24);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 8, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x7D, "c1ccccc1 atom_mask");
    ASSERT_EQ(struct_mask, 0x82, "c1ccccc1 struct_mask");
}

void test_bitmask_bracket_atom() {
    printf("\n--- Bitmask: Bracket Atom ---\n");
    // "[NH4+]C" = positions 0..6
    // atoms: [(0) is BRACKET -> atom, C(6) -> atom => bits 0,6 = 0x41
    // struct: none (N,H,4,+,] are inside bracket, consumed by handle_atom)
    char input[33] = "[NH4+]C";
    memset(input + 7, 0, 25);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 7, &atom_mask, &struct_mask);

    // [ at pos 0 -> atom_mask bit 0; C at pos 6 -> atom_mask bit 6
    // bracket internals (N,H,4,+,]) are NOT atoms or struct
    // But classify_chars_avx2 classifies N as UPPER, H as UPPER, 4 as DIGIT, ] as BRACKET
    // So atom_mask will have bits for N(1), H(2) too; struct_mask will have 4(3)
    // The key insight: handle_atom skips to ']' so extra bits inside brackets are harmless
    // BUT we need [ to be in atom_mask (it triggers handle_atom)
    // Bracket '[' -> atom_mask bit 0 = yes
    // The internal chars get classified but handle_atom's skip-to-']' means they're consumed
    ASSERT_EQ(atom_mask & 0x01, 0x01, "[NH4+]C bracket starts atom");
    ASSERT_EQ(atom_mask & 0x40, 0x40, "[NH4+]C has C at pos 6");
}

int main() {
    printf("========================================\n");
    printf("  SIMD Bit-Scan Unit Tests\n");
    printf("========================================\n");

    test_bitmask_simple_atoms();
    test_bitmask_with_branches();
    test_bitmask_with_rings();
    test_bitmask_with_bonds();
    test_bitmask_aromatic();
    test_bitmask_bracket_atom();

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");

    return tests_passed == tests_total ? 0 : 1;
}
```

- [ ] **Step 2: Add `generate_chunk_masks` declaration to header**

Add to `vme/include/vme_swar_parser.h` before `#endif`:

```c
/**
 * @brief Generate atom and structure bitmasks for a chunk of classified chars
 *
 * Uses AVX2 to produce two 32-bit masks from up to 32 input characters:
 * - atom_mask: bits set where UPPER, LOWER, or BRACKET chars appear
 * - struct_mask: bits set where DIGIT, BOND, BRANCH, or PERCENT chars appear
 *
 * @param input Raw input characters
 * @param len Number of valid characters (<=32)
 * @param out_atom_mask Output bitmask for atom positions
 * @param out_struct_mask Output bitmask for structure positions
 */
void generate_chunk_masks(const char* input, int len,
                          uint32_t* out_atom_mask, uint32_t* out_struct_mask);
```

- [ ] **Step 3: Implement `generate_chunk_masks` in vme_swar_parser.c**

Add to end of `vme/src/vme_swar_parser.c`:

```c
void generate_chunk_masks(const char* input, int len,
                          uint32_t* out_atom_mask, uint32_t* out_struct_mask) {
    CharClass classes[32] __attribute__((aligned(32)));
    memset(classes, CHAR_CLASS_IGNORE, 32);

    if (len >= 32) {
        classify_chars_avx2(input, classes, 32);
    } else {
        classify_chars_avx2(input, classes, len);
    }

    // Compare each class byte against atom classes and struct classes
    // Atom: UPPER(0), LOWER(1), BRACKET(6)
    // Struct: DIGIT(2), BOND(3), BRANCH(4), PERCENT(7)

    __m256i cls_vec = _mm256_loadu_si256((const __m256i*)classes);

    // Atom mask: class == 0 OR class == 1 OR class == 6
    __m256i is_upper  = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_UPPER));
    __m256i is_lower  = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_LOWER));
    __m256i is_bracket= _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_BRACKET));
    __m256i atom_vec  = _mm256_or_si256(is_upper, _mm256_or_si256(is_lower, is_bracket));

    // Struct mask: class == 2 OR class == 3 OR class == 4 OR class == 7
    __m256i is_digit  = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_DIGIT));
    __m256i is_bond   = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_BOND));
    __m256i is_branch = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_BRANCH));
    __m256i is_pct    = _mm256_cmpeq_epi8(cls_vec, _mm256_set1_epi8(CHAR_CLASS_PERCENT));
    __m256i struct_vec= _mm256_or_si256(_mm256_or_si256(is_digit, is_bond),
                                         _mm256_or_si256(is_branch, is_pct));

    uint32_t amask = (uint32_t)_mm256_movemask_epi8(atom_vec);
    uint32_t smask = (uint32_t)_mm256_movemask_epi8(struct_vec);

    // Mask off bits beyond len
    if (len < 32) {
        uint32_t valid = (1U << len) - 1;
        amask &= valid;
        smask &= valid;
    }

    *out_atom_mask = amask;
    *out_struct_mask = smask;
}
```

- [ ] **Step 4: Add test_bitscan target to Makefile**

Add to `vme/tests/Makefile` after `test_connectivity` target:

```makefile
test_bitscan: test_bitscan.c $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_bitscan test_bitscan.c $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)
```

Add `test_bitscan` to the `all:` target and `clean:` rm list.

- [ ] **Step 5: Build and run test**

Run: `cd vme/tests && make test_bitscan && ./test_bitscan`
Expected: All bitmask tests PASS

- [ ] **Step 6: Commit**

```bash
git add vme/tests/test_bitscan.c vme/include/vme_swar_parser.h vme/src/vme_swar_parser.c vme/tests/Makefile
git commit -m "feat(vme): add SIMD bitmask generation for two-pass pipeline"
```

---

### Task 2: Two-Pass Main Loop in vme_connectivity.c

**Files:**
- Modify: `vme/src/vme_connectivity.c`
- Modify: `vme/tests/test_bitscan.c`

- [ ] **Step 1: Write failing test for two-pass connectivity**

Add to `vme/tests/test_bitscan.c`:

```c
#include "../include/vme_connectivity.h"

void test_twopass_ethanol() {
    printf("\n--- Two-Pass: Ethanol CCO ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    const char* ret = vme_swar_extract_bonds(
        "CCO\n", atoms, row_ptr, col_idx, bond_types, &meta,
        0, 0, 64, 128
    );

    tests_total++;
    if (meta.atom_count == 3) { printf("  [OK] Ethanol 3 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Ethanol atoms: got %d\n", meta.atom_count); }

    // Check edges: C-C and C-O = 2 undirected = 4 directed
    int total_edges = row_ptr[3] - row_ptr[0];
    tests_total++;
    if (total_edges == 4) { printf("  [OK] Ethanol 4 directed edges\n"); tests_passed++; }
    else { printf("  [FAIL] Ethanol edges: got %d\n", total_edges); }
}

void test_twopass_benzene() {
    printf("\n--- Two-Pass: Benzene c1ccccc1 ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds(
        "c1ccccc1\n", atoms, row_ptr, col_idx, bond_types, &meta,
        0, 0, 64, 128
    );

    tests_total++;
    if (meta.atom_count == 6) { printf("  [OK] Benzene 6 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Benzene atoms: got %d\n", meta.atom_count); }

    // 6 bonds (5 chain + 1 ring closure) = 12 directed edges
    int total_edges = row_ptr[6] - row_ptr[0];
    tests_total++;
    if (total_edges == 12) { printf("  [OK] Benzene 12 directed edges\n"); tests_passed++; }
    else { printf("  [FAIL] Benzene edges: got %d\n", total_edges); }
}

void test_twopass_ibuprofen() {
    printf("\n--- Two-Pass: Ibuprofen ---\n");
    int32_t atoms[128];
    uint32_t row_ptr[129], col_idx[256];
    uint8_t bond_types[256];
    VmeMoleculeMeta meta = {0};

    // CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O
    vme_swar_extract_bonds(
        "CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O\n",
        atoms, row_ptr, col_idx, bond_types, &meta,
        0, 0, 128, 256
    );

    tests_total++;
    if (meta.atom_count == 15) { printf("  [OK] Ibuprofen 15 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Ibuprofen atoms: got %d\n", meta.atom_count); }
}

void test_twopass_double_bond() {
    printf("\n--- Two-Pass: Double Bond C=C ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds(
        "C=C\n", atoms, row_ptr, col_idx, bond_types, &meta,
        0, 0, 64, 128
    );

    tests_total++;
    if (meta.atom_count == 2) { printf("  [OK] C=C 2 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] C=C atoms: got %d\n", meta.atom_count); }

    // Check bond type at col_idx[0] should be DOUBLE
    tests_total++;
    if (bond_types[0] == 2) { printf("  [OK] C=C double bond type\n"); tests_passed++; }
    else { printf("  [FAIL] C=C bond type: got %d\n", bond_types[0]); }
}
```

Add calls to main():

```c
    test_twopass_ethanol();
    test_twopass_benzene();
    test_twopass_ibuprofen();
    test_twopass_double_bond();
```

- [ ] **Step 2: Run tests to verify they pass with current scalar loop**

Run: `cd vme/tests && make test_bitscan && ./test_bitscan`
Expected: All PASS (validates test correctness against current implementation)

- [ ] **Step 3: Replace main loop in vme_connectivity.c with two-pass pipeline**

Replace lines 179-199 of `vme/src/vme_connectivity.c` (the `classify_chars_avx2` call + `for` loop) with:

```c
    // === TWO-PASS BIT-SCAN PIPELINE ===
    // Pass 1: Generate bitmasks per 32-byte chunk
    int num_chunks = (len + 31) / 32;
    uint32_t stack_atom_masks[64];
    uint32_t stack_struct_masks[64];
    uint32_t* atom_masks = stack_atom_masks;
    uint32_t* struct_masks = stack_struct_masks;
    if (num_chunks > 64) {
        atom_masks = (uint32_t*)malloc(num_chunks * sizeof(uint32_t));
        struct_masks = (uint32_t*)malloc(num_chunks * sizeof(uint32_t));
    }

    for (int c = 0; c < num_chunks; c++) {
        int chunk_len = (c < num_chunks - 1) ? 32 : (len - c * 32);
        generate_chunk_masks(s.input + c * 32, chunk_len,
                             &atom_masks[c], &struct_masks[c]);
    }

    // Pass 2: Consume bitmasks sequentially, jumping to relevant positions
    for (int c = 0; c < num_chunks; c++) {
        int base = c * 32;
        uint32_t amask = atom_masks[c];
        uint32_t smask = struct_masks[c];

        // Interleave atom and struct processing in position order
        uint32_t combined = amask | smask;
        while (combined) {
            int bit = __builtin_ctz(combined);
            int i = base + bit;
            if (i >= len) break;

            if (amask & (1U << bit)) {
                handle_atom(&s, &i);
                // handle_atom may advance i (brackets, two-char atoms)
                // Invalidate bits we skipped over
                if (i > base + bit) {
                    int skip_to = i - base;
                    if (skip_to < 32) {
                        uint32_t clear = (skip_to < 31) ? ((1U << (skip_to + 1)) - 1) : 0xFFFFFFFF;
                        amask &= ~clear;
                        smask &= ~clear;
                        combined &= ~clear;
                    } else {
                        break; // Skipped past this chunk
                    }
                }
            } else {
                // Structure character
                CharClass cls = CHAR_CLASS_LUT[(unsigned char)s.input[i]];
                switch(cls) {
                    case CHAR_CLASS_BRANCH:  handle_branch(&s, &i); break;
                    case CHAR_CLASS_BOND:    handle_bond(&s, &i); break;
                    case CHAR_CLASS_DIGIT:   handle_digit(&s, &i); break;
                    case CHAR_CLASS_PERCENT: handle_percent(&s, &i); break;
                    default: break;
                }
            }
            if (s.error) goto error;
            combined &= combined - 1; // Clear lowest bit
        }
    }

    if (num_chunks > 64) {
        free(atom_masks);
        free(struct_masks);
    }
```

Also add `extern` declaration for the LUT at top of `vme_connectivity.c`:

```c
extern const uint8_t CHAR_CLASS_LUT[256];
```

Remove the now-unused `classes` array allocation (lines 171-177) and `classify_chars_avx2` call (line 179), and the `classes` free in cleanup/error paths.

- [ ] **Step 4: Build and run tests**

Run: `cd vme/tests && make test_bitscan && ./test_bitscan`
Expected: All tests PASS (same results as scalar loop)

- [ ] **Step 5: Run existing benchmark to compare performance**

Run: `cd vme/tests && make benchmark_swar_parser && ./benchmark_swar_parser`
Expected: Throughput should be >= 7.79M mol/s (baseline). Target: >10M mol/s.

- [ ] **Step 6: Commit**

```bash
git add vme/src/vme_connectivity.c vme/tests/test_bitscan.c
git commit -m "perf(vme): replace scalar loop with two-pass SIMD bit-scan pipeline"
```

---

### Task 3: Validate on ChEMBL Dataset

**Files:**
- No new files

- [ ] **Step 1: Build and run ChEMBL benchmark**

Run: `cd vme/tests && make benchmark_chembl_real && ./benchmark_chembl_real ../../../benchmarks/datasets/chembl/chembl_smiles_only.txt`

Expected: Should parse 2.85M molecules successfully. Note throughput vs 7.79M baseline.

- [ ] **Step 2: Run correctness verification**

Run: `cd vme/tests && make verify_correctness_chembl && ./verify_correctness_chembl ../../../benchmarks/datasets/chembl/chembl_smiles_only.txt`

Expected: Same pass rate as before (100% on parseable molecules).

- [ ] **Step 3: Run the hybrid full benchmark**

Run: `cd benchmarks/src && make benchmark_hybrid_full && ./benchmark_hybrid_full ../datasets/chembl/chembl_smiles_only.txt`

Expected: Should show improvement vs the 12.70M mol/s baseline.

- [ ] **Step 4: Commit with results**

```bash
git commit --allow-empty -m "bench(vme): validate two-pass SIMD bit-scan on ChEMBL (X.XX M mol/s)"
```

Replace X.XX with actual measured throughput.

---

### Task 4: Optimize Hot Path

**Files:**
- Modify: `vme/src/vme_connectivity.c`

This task is conditional on profiling results from Task 3.

- [ ] **Step 1: Profile to find remaining bottleneck**

Run: `cd vme/tests && gcc -std=c99 -O2 -march=native -mavx2 -pg -I../../include -I../include -o bench_prof benchmark_swar_parser.c ../src/vme_connectivity.c ../src/vme_swar_parser.c -lm && ./bench_prof && gprof bench_prof gmon.out | head -30`

Identify: Which function consumes most time? Is it `generate_chunk_masks`, `handle_atom`, or the bit-scan loop itself?

- [ ] **Step 2: Apply targeted optimization based on profile**

Likely candidates:
- **If `generate_chunk_masks` is hot**: Fuse classification + mask generation into a single AVX2 pass (eliminate intermediate `classes[]` array)
- **If bit-scan loop is hot**: Unroll the combined mask iteration, process atom_mask and struct_mask separately instead of interleaving
- **If `handle_atom` is hot**: Already well-optimized, unlikely to gain much

- [ ] **Step 3: Re-run benchmark and verify correctness**

Run: `cd vme/tests && make benchmark_swar_parser && ./benchmark_swar_parser`
Run: `cd vme/tests && make test_bitscan && ./test_bitscan`

- [ ] **Step 4: Commit**

```bash
git add vme/src/vme_connectivity.c vme/src/vme_swar_parser.c
git commit -m "perf(vme): optimize two-pass hot path based on profiling"
```

---

### Task 5: Update Documentation and Benchmarks

**Files:**
- Modify: `vme/PERFORMANCE_TODO.md`
- Modify: `CLAUDE.md` (remove gap #2 if resolved)

- [ ] **Step 1: Update PERFORMANCE_TODO.md with new results**

Add entry with before/after throughput numbers and the technique used.

- [ ] **Step 2: Update CLAUDE.md if target met**

If >12M mol/s achieved single-thread, update the "Key Gaps to Address" section to reflect that SIMD bitmasking is implemented.

- [ ] **Step 3: Commit**

```bash
git add vme/PERFORMANCE_TODO.md CLAUDE.md
git commit -m "docs: update performance records with two-pass SIMD bit-scan results"
```
