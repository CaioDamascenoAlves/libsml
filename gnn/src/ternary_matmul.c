#include "../include/bitnet.h"
#include <string.h>
#include <immintrin.h>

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

static inline void extract_weight_masks_32(uint64_t packed_bits,
                                            uint32_t* pos_mask,
                                            uint32_t* neg_mask) {
    uint32_t lo_bits = 0, hi_bits = 0;
    for (int i = 0; i < 32; i++) {
        uint32_t code = (packed_bits >> (i * 2)) & 0x3;
        if (code & 1) lo_bits |= (1U << i);
        if (code & 2) hi_bits |= (1U << i);
    }
    *pos_mask = hi_bits & ~lo_bits;
    *neg_mask = ~hi_bits & ~lo_bits;
}

int32_t bitnet_dot_avx2(const uint32_t* packed_weights,
                        const int8_t* input, size_t n) {
    size_t n64 = (n + 63) / 64;
    uint64_t input_pos[64], input_neg[64]; /* up to 4096 features */
    (void)n64;
    bitnet_pack_input(input, input_pos, input_neg, n);

    int32_t total = 0;

    for (size_t i = 0; i < n; i += 32) {
        uint64_t packed_bits = (uint64_t)packed_weights[i / 16]
                             | ((uint64_t)packed_weights[i / 16 + 1] << 32);

        uint32_t w_pos, w_neg;
        extract_weight_masks_32(packed_bits, &w_pos, &w_neg);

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

        int pp = __builtin_popcount(w_pos & x_pos);
        int nn = __builtin_popcount(w_neg & x_neg);
        int pn = __builtin_popcount(w_pos & x_neg);
        int np = __builtin_popcount(w_neg & x_pos);

        total += (pp + nn) - (pn + np);
    }

    return total;
}

void bitnet_matvec_avx2(const uint32_t* packed_weights,
                        const int8_t* input, int32_t* output,
                        size_t rows, size_t cols) {
    size_t packed_cols = cols / BITNET_WEIGHTS_PER_U32;
    for (size_t r = 0; r < rows; r++) {
        output[r] = bitnet_dot_avx2(
            packed_weights + r * packed_cols, input, cols);
    }
}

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
