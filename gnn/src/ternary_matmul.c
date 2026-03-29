#include "../include/bitnet.h"
#include <string.h>
#include <immintrin.h>
#include <x86intrin.h>

uint32_t bitnet_pack16(const int8_t* weights) {
    uint32_t packed = 0;
    for (int i = 0; i < 16; i++) {
        uint32_t code;
        if (weights[i] == -1) code = 0;
        else if (weights[i] == 0) code = 1;
        else code = 2;  /* +1 */
        packed |= (code << (i * 2));
    }
    return packed;
}

void bitnet_unpack16(uint32_t packed, int8_t* out) {
    for (int i = 0; i < 16; i++) {
        uint32_t code = (packed >> (i * 2)) & 0x3;
        if (code == 0) out[i] = -1;
        else if (code == 1) out[i] = 0;
        else out[i] = 1;
    }
}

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

/**
 * @brief Extract pos/neg bitmasks from 32 packed ternary weights
 *
 * Encoding: 0b00=-1, 0b01=0, 0b10=+1 (2 bits per weight, LSB first)
 * Uses bit manipulation instead of PEXT (PEXT is slow on AMD Zen)
 */
static inline void extract_weight_masks_32(uint64_t packed_bits,
                                            uint32_t* pos_mask,
                                            uint32_t* neg_mask) {
    /* Separate even bits (lo) and odd bits (hi) in interleaved layout */
    uint64_t lo = packed_bits & 0x5555555555555555ULL;
    uint64_t hi = (packed_bits >> 1) & 0x5555555555555555ULL;

    /* pos (code=10): hi=1, lo=0; neg (code=00): hi=0, lo=0
     * These are at even bit positions (0,2,4,...). We need popcount to
     * work on contiguous 32-bit masks, so compact the even bits. */

    /* Parallel bit delete: remove odd positions, compact even bits */
    /* Stage 1: merge pairs */
    uint64_t p = hi & ~lo;
    p = (p | (p >> 1)) & 0x3333333333333333ULL;
    p = (p | (p >> 2)) & 0x0F0F0F0F0F0F0F0FULL;
    p = (p | (p >> 4)) & 0x00FF00FF00FF00FFULL;
    p = (p | (p >> 8)) & 0x0000FFFF0000FFFFULL;
    p = (p | (p >>16)) & 0x00000000FFFFFFFFULL;
    *pos_mask = (uint32_t)p;

    uint64_t n = ~hi & ~lo;
    n &= 0x5555555555555555ULL; /* mask to even positions only */
    n = (n | (n >> 1)) & 0x3333333333333333ULL;
    n = (n | (n >> 2)) & 0x0F0F0F0F0F0F0F0FULL;
    n = (n | (n >> 4)) & 0x00FF00FF00FF00FFULL;
    n = (n | (n >> 8)) & 0x0000FFFF0000FFFFULL;
    n = (n | (n >>16)) & 0x00000000FFFFFFFFULL;
    *neg_mask = (uint32_t)n;
}

/**
 * @brief Internal dot product using pre-packed input bitmasks
 */
static int32_t bitnet_dot_from_masks(const uint32_t* packed_weights,
                                      const uint64_t* input_pos,
                                      const uint64_t* input_neg,
                                      size_t n) {
    int64_t total = 0;

    /* Process 64 weights at a time: two groups of 32 */
    size_t i = 0;
    for (; i + 64 <= n; i += 64) {
        /* Extract weight masks for lower and upper 32 */
        uint64_t bits_lo = (uint64_t)packed_weights[i/16]
                         | ((uint64_t)packed_weights[i/16 + 1] << 32);
        uint64_t bits_hi = (uint64_t)packed_weights[i/16 + 2]
                         | ((uint64_t)packed_weights[i/16 + 3] << 32);
        uint32_t pos_lo, neg_lo, pos_hi, neg_hi;
        extract_weight_masks_32(bits_lo, &pos_lo, &neg_lo);
        extract_weight_masks_32(bits_hi, &pos_hi, &neg_hi);

        uint64_t w_pos = (uint64_t)pos_lo | ((uint64_t)pos_hi << 32);
        uint64_t w_neg = (uint64_t)neg_lo | ((uint64_t)neg_hi << 32);
        uint64_t x_pos = input_pos[i / 64];
        uint64_t x_neg = input_neg[i / 64];

        total += (int64_t)__builtin_popcountll(w_pos & x_pos)
               + (int64_t)__builtin_popcountll(w_neg & x_neg)
               - (int64_t)__builtin_popcountll(w_pos & x_neg)
               - (int64_t)__builtin_popcountll(w_neg & x_pos);
    }

    /* Handle 32-weight tail */
    if (i + 32 <= n) {
        uint64_t packed_bits = (uint64_t)packed_weights[i/16]
                             | ((uint64_t)packed_weights[i/16 + 1] << 32);
        uint32_t w_pos, w_neg;
        extract_weight_masks_32(packed_bits, &w_pos, &w_neg);

        uint32_t x_pos = (uint32_t)(input_pos[i / 64] >> (i % 64));
        uint32_t x_neg = (uint32_t)(input_neg[i / 64] >> (i % 64));

        total += __builtin_popcount(w_pos & x_pos)
               + __builtin_popcount(w_neg & x_neg)
               - __builtin_popcount(w_pos & x_neg)
               - __builtin_popcount(w_neg & x_pos);
    }

    return (int32_t)total;
}

int32_t bitnet_dot_avx2(const uint32_t* packed_weights,
                        const int8_t* input, size_t n) {
    uint64_t input_pos[64], input_neg[64];
    bitnet_pack_input(input, input_pos, input_neg, n);
    return bitnet_dot_from_masks(packed_weights, input_pos, input_neg, n);
}

void bitnet_matvec_avx2(const uint32_t* packed_weights,
                        const int8_t* input, int32_t* output,
                        size_t rows, size_t cols) {
    /* Pack input ONCE, reuse across all rows */
    uint64_t input_pos[64], input_neg[64]; /* up to 4096 features */
    bitnet_pack_input(input, input_pos, input_neg, cols);

    size_t packed_cols = cols / BITNET_WEIGHTS_PER_U32;
    for (size_t r = 0; r < rows; r++) {
        output[r] = bitnet_dot_from_masks(
            packed_weights + r * packed_cols, input_pos, input_neg, cols);
    }
}

void bitnet_pack_input(const int8_t* input,
                       uint64_t* pos_mask, uint64_t* neg_mask, size_t n) {
    __m256i zero = _mm256_setzero_si256();
    size_t i = 0;

    /* Process 64 elements at a time using two 32-byte AVX2 comparisons */
    for (; i + 64 <= n; i += 64) {
        __m256i a = _mm256_loadu_si256((const __m256i*)(input + i));
        __m256i b = _mm256_loadu_si256((const __m256i*)(input + i + 32));

        /* pos: input > 0 */
        uint32_t pos_lo = (uint32_t)_mm256_movemask_epi8(_mm256_cmpgt_epi8(a, zero));
        uint32_t pos_hi = (uint32_t)_mm256_movemask_epi8(_mm256_cmpgt_epi8(b, zero));

        /* neg: input < 0 (equivalent to 0 > input) */
        uint32_t neg_lo = (uint32_t)_mm256_movemask_epi8(_mm256_cmpgt_epi8(zero, a));
        uint32_t neg_hi = (uint32_t)_mm256_movemask_epi8(_mm256_cmpgt_epi8(zero, b));

        pos_mask[i / 64] = (uint64_t)pos_lo | ((uint64_t)pos_hi << 32);
        neg_mask[i / 64] = (uint64_t)neg_lo | ((uint64_t)neg_hi << 32);
    }

    /* Scalar tail for remaining elements */
    if (i < n) {
        uint64_t pmask = 0, nmask = 0;
        for (size_t j = 0; i + j < n; j++) {
            if (input[i + j] > 0) pmask |= (1ULL << j);
            else if (input[i + j] < 0) nmask |= (1ULL << j);
        }
        pos_mask[i / 64] = pmask;
        neg_mask[i / 64] = nmask;
    }
}
