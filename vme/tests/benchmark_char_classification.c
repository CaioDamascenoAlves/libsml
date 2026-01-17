/**
 * Benchmark: Character Classification (Scalar vs AVX2)
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/vme_swar_parser.h"

#define ITERATIONS 1000000
#define TEST_STRING "CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O.c1ccccc1.C1CCCCC1.[NH4+]"

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main() {
    printf("=== Character Classification Benchmark ===\n\n");

    const char* input = TEST_STRING;
    int len = strlen(input);
    CharClass* output = (CharClass*)malloc(len * sizeof(CharClass));

    printf("Test string: \"%s\"\n", input);
    printf("Length: %d bytes\n", len);
    printf("Iterations: %d\n\n", ITERATIONS);

    // Warm-up
    for (int i = 0; i < 1000; i++) {
        classify_chars_scalar(input, output, len);
    }

    // Benchmark scalar
    double start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        classify_chars_scalar(input, output, len);
    }
    double scalar_time = get_time_ms() - start;

    // Benchmark AVX2
    start = get_time_ms();
    for (int i = 0; i < ITERATIONS; i++) {
        classify_chars_avx2(input, output, len);
    }
    double avx2_time = get_time_ms() - start;

    // Results
    printf("Results:\n");
    printf("--------\n");
    printf("Scalar:  %.2f ms (%.2f M chars/s)\n",
           scalar_time, (ITERATIONS * len / 1e6) / (scalar_time / 1000.0));
    printf("AVX2:    %.2f ms (%.2f M chars/s)\n",
           avx2_time, (ITERATIONS * len / 1e6) / (avx2_time / 1000.0));
    printf("\nSpeedup: %.2fx\n", scalar_time / avx2_time);

    free(output);
    return 0;
}
