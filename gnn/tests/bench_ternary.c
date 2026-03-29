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

    const int COLS = 128;
    const int ROWS = 64;
    const int ITERATIONS = 1000000;

    int8_t w_raw[ROWS * COLS];
    for (int i = 0; i < ROWS * COLS; i++) w_raw[i] = (i % 3) - 1;

    uint32_t packed[ROWS * (COLS / 16)];
    for (int r = 0; r < ROWS; r++) {
        for (int k = 0; k < COLS / 16; k++) {
            packed[r * (COLS / 16) + k] = bitnet_pack16(w_raw + r * COLS + k * 16);
        }
    }

    float fp32_weights[ROWS * COLS];
    float fp32_input[COLS];
    float fp32_output[ROWS];
    for (int i = 0; i < ROWS * COLS; i++) fp32_weights[i] = (float)w_raw[i];

    int8_t input[COLS];
    for (int i = 0; i < COLS; i++) input[i] = (i % 2 == 0) ? 1 : -1;
    for (int i = 0; i < COLS; i++) fp32_input[i] = (float)input[i];

    int32_t ternary_output[ROWS];

    bitnet_matvec_avx2(packed, input, ternary_output, ROWS, COLS);
    fp32_matvec(fp32_weights, fp32_input, fp32_output, ROWS, COLS);

    double start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        bitnet_matvec_avx2(packed, input, ternary_output, ROWS, COLS);
    }
    double ternary_ms = get_time_ms() - start;

    start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        fp32_matvec(fp32_weights, fp32_input, fp32_output, ROWS, COLS);
    }
    double fp32_ms = get_time_ms() - start;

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
