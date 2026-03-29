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
