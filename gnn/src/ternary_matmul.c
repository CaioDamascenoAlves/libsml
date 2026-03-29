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
