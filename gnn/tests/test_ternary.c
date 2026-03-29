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
    for (int i = 0; i < 16; i++) ASSERT_EQ(unpacked[i], 1, "all +1");
}

void test_pack_all_negative() {
    printf("\n--- Pack All -1 ---\n");
    int8_t weights[16];
    for (int i = 0; i < 16; i++) weights[i] = -1;
    uint32_t packed = bitnet_pack16(weights);
    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);
    for (int i = 0; i < 16; i++) ASSERT_EQ(unpacked[i], -1, "all -1");
}

void test_pack_all_zero() {
    printf("\n--- Pack All 0 ---\n");
    int8_t weights[16];
    for (int i = 0; i < 16; i++) weights[i] = 0;
    uint32_t packed = bitnet_pack16(weights);
    int8_t unpacked[16];
    bitnet_unpack16(packed, unpacked);
    for (int i = 0; i < 16; i++) ASSERT_EQ(unpacked[i], 0, "all 0");
}

void test_dot_scalar_basic() {
    printf("\n--- Dot Product Scalar Basic ---\n");
    int8_t w[16] = {1, -1, 0, 1, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    int8_t x[16] = {1,  1, 1,-1, 0,0,0,0, 0,0,0,0, 0,0,0,0};
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, -1, "dot([1,-1,0,1], [1,1,1,-1]) = -1");
}

void test_dot_scalar_identity() {
    printf("\n--- Dot Product Scalar Identity ---\n");
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 1; x[i] = 1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, 16, "dot(all_1, all_1) = 16");
}

void test_dot_scalar_orthogonal() {
    printf("\n--- Dot Product Scalar Orthogonal ---\n");
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 0; x[i] = 1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, 0, "dot(all_0, all_1) = 0");
}

void test_dot_scalar_anti() {
    printf("\n--- Dot Product Scalar Anti ---\n");
    int8_t w[16], x[16];
    for (int i = 0; i < 16; i++) { w[i] = 1; x[i] = -1; }
    uint32_t packed = bitnet_pack16(w);
    int32_t result = bitnet_dot_scalar(&packed, x, 16);
    ASSERT_EQ(result, -16, "dot(all_1, all_-1) = -16");
}

int main() {
    printf("========================================\n");
    printf("  BitNet Ternary MatMul Tests\n");
    printf("========================================\n");
    test_pack_unpack_basic();
    test_pack_all_positive();
    test_pack_all_negative();
    test_pack_all_zero();
    test_dot_scalar_basic();
    test_dot_scalar_identity();
    test_dot_scalar_orthogonal();
    test_dot_scalar_anti();
    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");
    return tests_passed == tests_total ? 0 : 1;
}
