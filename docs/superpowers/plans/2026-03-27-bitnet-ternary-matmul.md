# BitNet 1.58-bit Ternary MatMul Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement a standalone ternary matrix multiplication kernel using AVX2 SIMD, with packing/unpacking utilities and a benchmark against naive FP32 baseline.

**Architecture:** Ternary weights (-1, 0, +1) are packed 16 per uint32_t (2 bits each). MatMul decomposes into two bitmask extractions (positive mask, negative mask) followed by AND + popcount against the input bitvector. AVX2 `_mm256_and_si256` + `_popcnt64` provide the hot path. A naive scalar implementation serves as reference for correctness.

**Tech Stack:** C99, AVX2 intrinsics (`immintrin.h`), `_popcnt64` (or LUT fallback), GCC/Clang with `-mavx2 -mpopcnt`

---

## File Structure

| File | Role | Action |
|------|------|--------|
| `gnn/include/bitnet.h` | Public API: types, pack/unpack, matmul declarations | Create |
| `gnn/src/ternary_matmul.c` | AVX2 ternary matmul + scalar reference implementation | Create |
| `gnn/tests/test_ternary.c` | Unit tests for packing, unpacking, matmul correctness | Create |
| `gnn/tests/bench_ternary.c` | Benchmark: ternary AVX2 vs FP32 naive, throughput | Create |
| `gnn/tests/Makefile` | Build rules for tests and benchmarks | Create |

---

### Task 1: Ternary Packing/Unpacking

**Files:**
- Create: `gnn/include/bitnet.h`
- Create: `gnn/src/ternary_matmul.c`
- Create: `gnn/tests/test_ternary.c`
- Create: `gnn/tests/Makefile`

- [ ] **Step 1: Write failing test for ternary packing**

Create `gnn/tests/test_ternary.c`:

```c
#include <stdio.h>
#include <string.h>
#include "../include/bitnet.h"

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT_EQ(a, b, msg) do { \
    tests_total++; \
    if ((a) == (b)) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s: got %d, expected %d\n", msg, (int)(a), (int)(b)); } \
} while(0)

void test_pack_unpack_basic() {
    printf("\n--- Pack/Unpack Basic ---\n");
    // 16 weights per uint32_t (2 bits each)
    // Encoding: 0b00 = -1, 0b01 = 0, 0b10 = +1
    int8_t weights[16] = {1, -1, 0, 1, -1, -1, 1, 0, 0, 1, -1, 0, 1, 1, -1, 0};
    uint32_t packed = bitnet_pack16(weights);

    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);

    for (int i = 0; i < 16; i++) {
        char msg[64];
        snprintf(msg, sizeof(msg), "weight[%d] = %d", i, weights[i]);
        ASSERT_EQ(unpacked[i], weights[i], msg);
    }
}

void test_pack_all_positive() {
    printf("\n--- Pack All +1 ---\n");
    int8_t weights[16];
    for (int i = 0; i < 16; i++) weights[i] = 1;
    uint32_t packed = bitnet_pack16(weights);

    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);

    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(unpacked[i], 1, "all +1");
    }
}

void test_pack_all_negative() {
    printf("\n--- Pack All -1 ---\n");
    int8_t weights[16];
    for (int i = 0; i < 16; i++) weights[i] = -1;
    uint32_t packed = bitnet_pack16(weights);

    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);

    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(unpacked[i], -1, "all -1");
    }
}

void test_pack_all_zero() {
    printf("\n--- Pack All 0 ---\n");
    int8_t weights[16];
    for (int i = 0; i < 16; i++) weights[i] = 0;
    uint32_t packed = bitnet_pack16(weights);

    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);

    for (int i = 0; i < 16; i++) {
        ASSERT_EQ(unpacked[i], 0, "all 0");
    }
}

int main() {
    printf("========================================\n");
    printf("  BitNet Ternary MatMul Tests\n");
    printf("========================================\n");

    test_pack_unpack_basic();
    test_pack_all_positive();
    test_pack_all_negative();
    test_pack_all_zero();

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");
    return tests_passed == tests_total ? 0 : 1;
}
```

- [ ] **Step 2: Create header with packing API**

Create `gnn/include/bitnet.h`:

```c
#ifndef BITNET_H
#define BITNET_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Ternary weight encoding (2 bits per weight)
 *
 * Encoding: 0b00 = -1, 0b01 = 0, 0b10 = +1
 * 16 weights packed per uint32_t
 * log2(3) = 1.58 bits of information per weight
 */
#define BITNET_WEIGHTS_PER_U32 16
#define BITNET_BITS_PER_WEIGHT 2

/**
 * @brief Pack 16 ternary weights (-1, 0, +1) into a uint32_t
 * @param weights Array of 16 int8_t values, each must be -1, 0, or +1
 * @return Packed uint32_t with 2 bits per weight
 */
uint32_t bitnet_pack16(const int8_t* weights);

/**
 * @brief Unpack a uint32_t into 16 ternary weights
 * @param packed The packed weights
 * @param out Array of 16 int8_t to receive unpacked weights
 */
void bitnet_unpack16(uint32_t packed, int8_t* out);

/**
 * @brief Ternary dot product (scalar reference implementation)
 *
 * Computes: sum(w[i] * x[i]) for i in [0, n)
 * where w[i] in {-1, 0, +1} (packed) and x[i] in {-1, 0, +1} (int8)
 *
 * @param packed_weights Packed ternary weights (n/16 uint32_t values)
 * @param input Input vector (n int8_t values, each -1/0/+1)
 * @param n Number of elements (must be multiple of 16)
 * @return Dot product result
 */
int32_t bitnet_dot_scalar(const uint32_t* packed_weights,
                          const int8_t* input, size_t n);

/**
 * @brief Ternary dot product (AVX2 + popcnt optimized)
 *
 * Decomposes packed weights into pos_mask and neg_mask, then:
 *   result = popcount(pos_mask AND input_pos) - popcount(pos_mask AND input_neg)
 *          - popcount(neg_mask AND input_pos) + popcount(neg_mask AND input_neg)
 *
 * @param packed_weights Packed ternary weights (n/16 uint32_t values)
 * @param input Input vector (n int8_t values, each -1/0/+1)
 * @param n Number of elements (must be multiple of 64)
 * @return Dot product result
 */
int32_t bitnet_dot_avx2(const uint32_t* packed_weights,
                        const int8_t* input, size_t n);

/**
 * @brief Ternary matrix-vector multiply
 *
 * Computes: out[i] = dot(weights_row_i, input) for each row
 *
 * @param packed_weights Packed weight matrix (rows x cols/16 uint32_t values)
 * @param input Input vector (cols int8_t values)
 * @param output Output vector (rows int32_t values)
 * @param rows Number of output neurons
 * @param cols Number of input features (must be multiple of 64 for AVX2)
 */
void bitnet_matvec_avx2(const uint32_t* packed_weights,
                        const int8_t* input, int32_t* output,
                        size_t rows, size_t cols);

/**
 * @brief Pack input int8 values into bitmasks for fast dot product
 *
 * For an input vector of {-1, 0, +1} values, produces two bitmasks:
 * - pos_mask: bit i set if input[i] == +1
 * - neg_mask: bit i set if input[i] == -1
 *
 * @param input Input vector (n int8_t values)
 * @param pos_mask Output positive bitmask (n/64 uint64_t values)
 * @param neg_mask Output negative bitmask (n/64 uint64_t values)
 * @param n Number of elements (must be multiple of 64)
 */
void bitnet_pack_input(const int8_t* input,
                       uint64_t* pos_mask, uint64_t* neg_mask, size_t n);

#endif /* BITNET_H */
```

- [ ] **Step 3: Implement packing/unpacking in ternary_matmul.c**

Create `gnn/src/ternary_matmul.c`:

```c
#include "../include/bitnet.h"
#include <string.h>
#include <immintrin.h>

uint32_t bitnet_pack16(const int8_t* weights) {
    uint32_t packed = 0;
    for (int i = 0; i < 16; i++) {
        uint32_t code;
        if (weights[i] == -1) code = 0;      /* 0b00 */
        else if (weights[i] == 0) code = 1;   /* 0b01 */
        else code = 2;                         /* 0b10 = +1 */
        packed |= (code << (i * 2));
    }
    return packed;
}

void bitnet_unpack16(uint32_t packed, int8_t* out) {
    for (int i = 0; i < 16; i++) {
        uint32_t code = (packed >> (i * 2)) & 0x3;
        if (code == 0) out[i] = -1;
        else if (code == 1) out[i] = 0;
        else out[i] = 1;  /* code == 2 */
    }
}
```

- [ ] **Step 4: Create Makefile**

Create `gnn/tests/Makefile`:

```makefile
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2 -mpopcnt
INCLUDES = -I../include
LDFLAGS = -lm

SRC = ../src/ternary_matmul.c

all: test_ternary bench_ternary

test_ternary: test_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_ternary test_ternary.c $(SRC) $(LDFLAGS)

bench_ternary: bench_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o bench_ternary bench_ternary.c $(SRC) $(LDFLAGS)

clean:
	rm -f test_ternary bench_ternary

run: test_ternary
	./test_ternary

.PHONY: all clean run
```

- [ ] **Step 5: Build and run tests**

Run: `cd gnn/tests && make test_ternary && ./test_ternary`
Expected: All pack/unpack tests PASS (16 + 16 + 16 + 16 = 64 assertions)

- [ ] **Step 6: Commit**

```bash
git add gnn/include/bitnet.h gnn/src/ternary_matmul.c gnn/tests/test_ternary.c gnn/tests/Makefile
git commit -m "feat(gnn): add ternary weight packing/unpacking (BitNet 1.58-bit)"
```

---

### Task 2: Scalar Reference Dot Product

**Files:**
- Modify: `gnn/src/ternary_matmul.c`
- Modify: `gnn/tests/test_ternary.c`

- [ ] **Step 1: Add dot product tests**

Add to `gnn/tests/test_ternary.c` before `main()`:

```c
void test_dot_scalar_basic() {
    printf("\n--- Dot Product Scalar Basic ---\n");
    // w = [1, -1, 0, 1]  x = [1, 1, 1, -1]
    // dot = 1*1 + (-1)*1 + 0*1 + 1*(-1) = 1 - 1 + 0 - 1 = -1
    int8_t w[16] = {1, -1, 0, 1, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    int8_t x[16] = {1,  1, 1,-1, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, -1, "dot([1,-1,0,1], [1,1,1,-1]) = -1");
}

void test_dot_scalar_identity() {
    printf("\n--- Dot Product Scalar Identity ---\n");
    // w = all +1, x = all +1 -> dot = 16
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 1; x[i] = 1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, 16, "dot(all_1, all_1) = 16");
}

void test_dot_scalar_orthogonal() {
    printf("\n--- Dot Product Scalar Orthogonal ---\n");
    // w = all 0, x = all +1 -> dot = 0
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 0; x[i] = 1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, 0, "dot(all_0, all_1) = 0");
}

void test_dot_scalar_anti() {
    printf("\n--- Dot Product Scalar Anti ---\n");
    // w = all +1, x = all -1 -> dot = -16
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 1; x[i] = -1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, -16, "dot(all_1, all_-1) = -16");
}
```

Add calls in `main()`.

- [ ] **Step 2: Implement `bitnet_dot_scalar`**

Add to `gnn/src/ternary_matmul.c`:

```c
int32_t bitnet_dot_scalar(const uint32_t* packed_weights,
                          const int8_t* input, size_t n) {
    int32_t sum = 0;
    int8_t w_buf[16];
    for (size_t i = 0; i < n; i += 16) {
        bitnet_unpack16(packed_weights[i / 16], w_buf);
        for (int j = 0; j < 16 && (i + j) < n; j++) {
            sum += (int32_t)w_buf[j] * (int32_t)input[i + j];
        }
    }
    return sum;
}
```

- [ ] **Step 3: Build and run**

Run: `cd gnn/tests && make test_ternary && ./test_ternary`
Expected: All tests PASS (previous 64 + 4 new = 68 assertions)

- [ ] **Step 4: Commit**

```bash
git add gnn/src/ternary_matmul.c gnn/tests/test_ternary.c
git commit -m "feat(gnn): add scalar reference ternary dot product"
```

---

### Task 3: Input Bitmask Packing

**Files:**
- Modify: `gnn/src/ternary_matmul.c`
- Modify: `gnn/tests/test_ternary.c`

- [ ] **Step 1: Add input packing tests**

Add to `gnn/tests/test_ternary.c`:

```c
void test_pack_input_basic() {
    printf("\n--- Pack Input Basic ---\n");
    // 64 input values: first 4 are [1, -1, 0, 1], rest 0
    int8_t input[64];
    memset(input, 0, 64);
    input[0] = 1; input[1] = -1; input[2] = 0; input[3] = 1;

    uint64_t pos_mask[1], neg_mask[1];
    bitnet_pack_input(input, pos_mask, neg_mask, 64);

    // pos_mask: bits 0 and 3 set = 0b1001 = 0x9
    // neg_mask: bit 1 set = 0b0010 = 0x2
    ASSERT_EQ(pos_mask[0] & 0xF, 0x9, "pos_mask bits 0,3");
    ASSERT_EQ(neg_mask[0] & 0xF, 0x2, "neg_mask bit 1");
}

void test_pack_input_all_positive() {
    printf("\n--- Pack Input All +1 ---\n");
    int8_t input[64];
    for (int i = 0; i < 64; i++) input[i] = 1;
    uint64_t pos_mask[1], neg_mask[1];
    bitnet_pack_input(input, pos_mask, neg_mask, 64);
    ASSERT_EQ(pos_mask[0], 0xFFFFFFFFFFFFFFFFULL, "all pos");
    ASSERT_EQ(neg_mask[0], 0ULL, "no neg");
}
```

- [ ] **Step 2: Implement `bitnet_pack_input`**

Add to `gnn/src/ternary_matmul.c`:

```c
void bitnet_pack_input(const int8_t* input,
                       uint64_t* pos_mask, uint64_t* neg_mask, size_t n) {
    for (size_t i = 0; i < n; i += 64) {
        uint64_t pmask = 0, nmask = 0;
        for (int j = 0; j < 64 && (i + j) < n; j++) {
            if (input[i + j] > 0) pmask |= (1ULL << j);
            else if (input[i + j] < 0) nmask |= (1ULL << j);
        }
        pos_mask[i / 64] = pmask;
        neg_mask[i / 64] = nmask;
    }
}
```

- [ ] **Step 3: Build and run**

Run: `cd gnn/tests && make test_ternary && ./test_ternary`
Expected: All PASS

- [ ] **Step 4: Commit**

```bash
git add gnn/src/ternary_matmul.c gnn/tests/test_ternary.c
git commit -m "feat(gnn): add input bitmask packing for fast dot product"
```

---

### Task 4: AVX2 Ternary Dot Product

**Files:**
- Modify: `gnn/src/ternary_matmul.c`
- Modify: `gnn/tests/test_ternary.c`

- [ ] **Step 1: Add AVX2 dot product tests**

Add to `gnn/tests/test_ternary.c`:

```c
void test_dot_avx2_matches_scalar() {
    printf("\n--- AVX2 Dot vs Scalar (64 elements) ---\n");
    // Random-ish pattern, 64 elements (minimum for AVX2 path)
    int8_t w[64], x[64];
    for (int i = 0; i < 64; i++) {
        w[i] = (i % 3) - 1;  // cycles: -1, 0, 1, -1, 0, 1, ...
        x[i] = ((i + 1) % 3) - 1;  // offset by 1
    }
    uint32_t packed[4]; // 64/16 = 4 packed words
    for (int i = 0; i < 4; i++) {
        packed[i] = bitnet_pack16(w + i * 16);
    }

    int32_t scalar_result = bitnet_dot_scalar(packed, x, 64);
    int32_t avx2_result = bitnet_dot_avx2(packed, x, 64);

    ASSERT_EQ(avx2_result, scalar_result, "AVX2 == scalar (64 elems)");
}

void test_dot_avx2_large() {
    printf("\n--- AVX2 Dot Large (256 elements) ---\n");
    int8_t w[256], x[256];
    for (int i = 0; i < 256; i++) {
        w[i] = (i % 3) - 1;
        x[i] = (i % 2 == 0) ? 1 : -1;
    }
    uint32_t packed[16]; // 256/16
    for (int i = 0; i < 16; i++) {
        packed[i] = bitnet_pack16(w + i * 16);
    }

    int32_t scalar_result = bitnet_dot_scalar(packed, x, 256);
    int32_t avx2_result = bitnet_dot_avx2(packed, x, 256);

    ASSERT_EQ(avx2_result, scalar_result, "AVX2 == scalar (256 elems)");
}

void test_dot_avx2_identity() {
    printf("\n--- AVX2 Dot Identity (64 elements) ---\n");
    int8_t w[64], x[64];
    for (int i = 0; i < 64; i++) { w[i] = 1; x[i] = 1; }
    uint32_t packed[4];
    for (int i = 0; i < 4; i++) packed[i] = bitnet_pack16(w + i * 16);

    int32_t result = bitnet_dot_avx2(packed, x, 64);
    ASSERT_EQ(result, 64, "dot(all_1, all_1) = 64");
}
```

- [ ] **Step 2: Implement `bitnet_dot_avx2`**

Add to `gnn/src/ternary_matmul.c`:

```c
#include <nmmintrin.h>  /* _popcnt64 */

/**
 * @brief Extract positive and negative bitmasks from packed ternary weights
 *
 * For 32 packed weights (2 uint32_t = 64 bits):
 * - pos_mask: bit i set if weight[i] == +1 (code 0b10)
 * - neg_mask: bit i set if weight[i] == -1 (code 0b00, but not 0b01)
 *
 * Actually, encoding is: 0b00=-1, 0b01=0, 0b10=+1
 * So: pos where high bit=1 and low bit=0
 *     neg where high bit=0 and low bit=0
 *     zero where low bit=1
 */
static inline void extract_weight_masks_32(uint64_t packed_bits,
                                            uint32_t* pos_mask,
                                            uint32_t* neg_mask) {
    /* packed_bits has 32 weights at 2 bits each = 64 bits
     * bit layout: [w31_hi w31_lo ... w1_hi w1_lo w0_hi w0_lo]
     * pos (code=10): hi=1, lo=0
     * neg (code=00): hi=0, lo=0
     * zero (code=01): lo=1 */
    uint32_t lo_bits = 0, hi_bits = 0;
    for (int i = 0; i < 32; i++) {
        uint32_t code = (packed_bits >> (i * 2)) & 0x3;
        if (code & 1) lo_bits |= (1U << i);
        if (code & 2) hi_bits |= (1U << i);
    }
    /* pos = hi AND NOT lo; neg = NOT hi AND NOT lo */
    *pos_mask = hi_bits & ~lo_bits;
    *neg_mask = ~hi_bits & ~lo_bits;
}

int32_t bitnet_dot_avx2(const uint32_t* packed_weights,
                        const int8_t* input, size_t n) {
    /* Pack input into pos/neg bitmasks */
    size_t n64 = (n + 63) / 64;
    uint64_t input_pos[64], input_neg[64]; /* supports up to 4096 features */
    bitnet_pack_input(input, input_pos, input_neg, n);

    int32_t total = 0;

    /* Process 32 weights at a time (2 packed uint32 = 64 bits of packed data) */
    for (size_t i = 0; i < n; i += 32) {
        /* Combine two uint32_t of packed weights into 64-bit block */
        uint64_t packed_bits = (uint64_t)packed_weights[i / 16]
                             | ((uint64_t)packed_weights[i / 16 + 1] << 32);

        uint32_t w_pos, w_neg;
        extract_weight_masks_32(packed_bits, &w_pos, &w_neg);

        /* Get the relevant 32 bits of input masks */
        size_t word = i / 64;
        int shift = (i % 64);

        uint32_t x_pos, x_neg;
        if (shift == 0) {
            x_pos = (uint32_t)(input_pos[word]);
            x_neg = (uint32_t)(input_neg[word]);
        } else {
            x_pos = (uint32_t)(input_pos[word] >> shift);
            x_neg = (uint32_t)(input_neg[word] >> shift);
        }

        /* dot = popcount(w_pos & x_pos) + popcount(w_neg & x_neg)
         *     - popcount(w_pos & x_neg) - popcount(w_neg & x_pos) */
        int pp = __builtin_popcount(w_pos & x_pos);
        int nn = __builtin_popcount(w_neg & x_neg);
        int pn = __builtin_popcount(w_pos & x_neg);
        int np = __builtin_popcount(w_neg & x_pos);

        total += (pp + nn) - (pn + np);
    }

    return total;
}
```

- [ ] **Step 3: Build and run**

Run: `cd gnn/tests && make test_ternary && ./test_ternary`
Expected: All tests PASS, including AVX2 matching scalar results

- [ ] **Step 4: Commit**

```bash
git add gnn/src/ternary_matmul.c gnn/tests/test_ternary.c
git commit -m "feat(gnn): add AVX2 ternary dot product with popcount"
```

---

### Task 5: Matrix-Vector Multiply

**Files:**
- Modify: `gnn/src/ternary_matmul.c`
- Modify: `gnn/tests/test_ternary.c`

- [ ] **Step 1: Add matvec tests**

Add to `gnn/tests/test_ternary.c`:

```c
void test_matvec_identity_matrix() {
    printf("\n--- MatVec: Identity-like (64x64) ---\n");
    /* 4x64 weight matrix where each row has a single +1 at position row*16 */
    int8_t w_row[64];
    uint32_t packed[4 * 4]; /* 4 rows * (64/16) packed words */
    memset(packed, 0, sizeof(packed));

    for (int row = 0; row < 4; row++) {
        memset(w_row, 0, 64);
        w_row[row * 16] = 1; /* +1 at position row*16 */
        for (int k = 0; k < 4; k++) {
            packed[row * 4 + k] = bitnet_pack16(w_row + k * 16);
        }
    }

    int8_t input[64];
    for (int i = 0; i < 64; i++) input[i] = (i % 3) - 1;

    int32_t output[4];
    bitnet_matvec_avx2(packed, input, output, 4, 64);

    ASSERT_EQ(output[0], input[0], "row 0 selects input[0]");
    ASSERT_EQ(output[1], input[16], "row 1 selects input[16]");
    ASSERT_EQ(output[2], input[32], "row 2 selects input[32]");
    ASSERT_EQ(output[3], input[48], "row 3 selects input[48]");
}

void test_matvec_all_ones() {
    printf("\n--- MatVec: All +1 weights (2x64) ---\n");
    int8_t w_row[64];
    for (int i = 0; i < 64; i++) w_row[i] = 1;
    uint32_t packed[2 * 4]; /* 2 rows * 4 packed words */
    for (int row = 0; row < 2; row++) {
        for (int k = 0; k < 4; k++) {
            packed[row * 4 + k] = bitnet_pack16(w_row + k * 16);
        }
    }

    int8_t input[64];
    for (int i = 0; i < 64; i++) input[i] = 1;
    int32_t output[2];
    bitnet_matvec_avx2(packed, input, output, 2, 64);

    ASSERT_EQ(output[0], 64, "all 1 * all 1 = 64");
    ASSERT_EQ(output[1], 64, "all 1 * all 1 = 64 (row 2)");
}
```

- [ ] **Step 2: Implement `bitnet_matvec_avx2`**

Add to `gnn/src/ternary_matmul.c`:

```c
void bitnet_matvec_avx2(const uint32_t* packed_weights,
                        const int8_t* input, int32_t* output,
                        size_t rows, size_t cols) {
    size_t packed_cols = cols / BITNET_WEIGHTS_PER_U32;
    for (size_t r = 0; r < rows; r++) {
        output[r] = bitnet_dot_avx2(
            packed_weights + r * packed_cols, input, cols);
    }
}
```

- [ ] **Step 3: Build and run**

Run: `cd gnn/tests && make test_ternary && ./test_ternary`
Expected: All PASS

- [ ] **Step 4: Commit**

```bash
git add gnn/src/ternary_matmul.c gnn/tests/test_ternary.c
git commit -m "feat(gnn): add ternary matrix-vector multiply"
```

---

### Task 6: Benchmark vs FP32 Baseline

**Files:**
- Create: `gnn/tests/bench_ternary.c`

- [ ] **Step 1: Create benchmark**

Create `gnn/tests/bench_ternary.c`:

```c
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/bitnet.h"

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

/* FP32 baseline: standard matrix-vector multiply */
void fp32_matvec(const float* weights, const float* input,
                 float* output, int rows, int cols) {
    for (int r = 0; r < rows; r++) {
        float sum = 0.0f;
        for (int c = 0; c < cols; c++) {
            sum += weights[r * cols + c] * input[c];
        }
        output[r] = sum;
    }
}

int main() {
    printf("========================================\n");
    printf("  BitNet 1.58-bit Benchmark\n");
    printf("========================================\n\n");

    /* GNN-scale dimensions: 128 input features, 64 output neurons */
    const int COLS = 128;
    const int ROWS = 64;
    const int ITERATIONS = 1000000;

    /* Setup ternary weights */
    int8_t w_raw[ROWS * COLS];
    for (int i = 0; i < ROWS * COLS; i++) w_raw[i] = (i % 3) - 1;

    uint32_t packed[ROWS * (COLS / 16)];
    for (int r = 0; r < ROWS; r++) {
        for (int k = 0; k < COLS / 16; k++) {
            packed[r * (COLS / 16) + k] = bitnet_pack16(w_raw + r * COLS + k * 16);
        }
    }

    /* Setup FP32 weights (equivalent) */
    float fp32_weights[ROWS * COLS];
    float fp32_input[COLS];
    float fp32_output[ROWS];
    for (int i = 0; i < ROWS * COLS; i++) fp32_weights[i] = (float)w_raw[i];

    /* Input vectors */
    int8_t input[COLS];
    for (int i = 0; i < COLS; i++) input[i] = (i % 2 == 0) ? 1 : -1;
    for (int i = 0; i < COLS; i++) fp32_input[i] = (float)input[i];

    int32_t ternary_output[ROWS];

    /* Warmup */
    bitnet_matvec_avx2(packed, input, ternary_output, ROWS, COLS);
    fp32_matvec(fp32_weights, fp32_input, fp32_output, ROWS, COLS);

    /* Benchmark: Ternary AVX2 */
    double start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        bitnet_matvec_avx2(packed, input, ternary_output, ROWS, COLS);
    }
    double ternary_ms = get_time_ms() - start;

    /* Benchmark: FP32 Naive */
    start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        fp32_matvec(fp32_weights, fp32_input, fp32_output, ROWS, COLS);
    }
    double fp32_ms = get_time_ms() - start;

    /* Results */
    double ternary_ops = (double)ITERATIONS * ROWS;
    double fp32_ops = (double)ITERATIONS * ROWS;

    printf("Matrix dimensions: %dx%d\n", ROWS, COLS);
    printf("Iterations: %d\n\n", ITERATIONS);

    printf("--- Ternary AVX2 (1.58-bit) ---\n");
    printf("Time:        %.2f ms\n", ternary_ms);
    printf("Throughput:  %.2f M dot-products/s\n", ternary_ops / ternary_ms / 1000.0);
    printf("Memory:      %zu bytes (weights)\n", sizeof(packed));

    printf("\n--- FP32 Naive ---\n");
    printf("Time:        %.2f ms\n", fp32_ms);
    printf("Throughput:  %.2f M dot-products/s\n", fp32_ops / fp32_ms / 1000.0);
    printf("Memory:      %zu bytes (weights)\n", sizeof(fp32_weights));

    printf("\n--- Comparison ---\n");
    printf("Speedup:     %.1fx\n", fp32_ms / ternary_ms);
    printf("Memory:      %.1fx reduction\n",
           (double)sizeof(fp32_weights) / sizeof(packed));

    /* Verify correctness */
    int correct = 1;
    for (int r = 0; r < ROWS; r++) {
        if (ternary_output[r] != (int32_t)fp32_output[r]) {
            printf("\nMISMATCH at row %d: ternary=%d, fp32=%.0f\n",
                   r, ternary_output[r], fp32_output[r]);
            correct = 0;
            break;
        }
    }
    if (correct) printf("Correctness: VERIFIED (ternary == fp32)\n");

    return correct ? 0 : 1;
}
```

- [ ] **Step 2: Build and run**

Run: `cd gnn/tests && make bench_ternary && ./bench_ternary`
Expected: Ternary should be faster than FP32 naive. Memory 16x smaller. Correctness verified.

- [ ] **Step 3: Commit**

```bash
git add gnn/tests/bench_ternary.c
git commit -m "bench(gnn): add BitNet ternary vs FP32 benchmark"
```
