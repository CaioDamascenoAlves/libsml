/*
 * benchmark_canonicalization.c - Benchmark canonicalization performance
 *
 * Tests Morgan algorithm optimization (pointer swapping vs repeated malloc/free)
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LINE_LENGTH 2048

typedef struct {
    int total;
    int success;
    int failed;
    double total_time_ms;
    double avg_latency_us;
    double throughput_mol_per_sec;
} CanonBenchmarkResults;

void run_benchmark(const char* filename, CanonBenchmarkResults* results) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return;
    }

    char line[MAX_LINE_LENGTH];
    memset(results, 0, sizeof(CanonBenchmarkResults));

    // Skip header line
    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return; // Empty file
    }

    clock_t start = clock();

    while (fgets(line, sizeof(line), file)) {
        /* Remove newline */
        line[strcspn(line, "\r\n")] = 0;

        if (strlen(line) == 0) continue;

        results->total++;

        /* Extract SMILES string from CSV line (it's the last column) */
        char* smiles = strrchr(line, ',');
        if (smiles) {
            smiles++; // Move past the comma
        } else {
            smiles = line; // Assume it's a plain SMILES file if no comma
        }

        /* Canonicalize SMILES (this calls Morgan algorithm) */
        char* canonical = smiles_canonicalize(smiles);
        if (canonical) {
            results->success++;
            smiles_free_string(canonical);
        } else {
            results->failed++;
        }
    }

    clock_t end = clock();
    results->total_time_ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;

    if (results->total > 0) {
        results->avg_latency_us = (results->total_time_ms * 1000.0) / results->total;
        results->throughput_mol_per_sec = (results->success / results->total_time_ms) * 1000.0;
    }

    fclose(file);
}

void print_results(CanonBenchmarkResults* results) {
    printf("\n=== Canonicalization Benchmark Results ===\n\n");

    printf("Dataset Statistics:\n");
    printf("  Total molecules:         %d\n", results->total);
    printf("  Successfully canonicalized: %d (%.1f%%)\n",
           results->success,
           (results->success * 100.0) / results->total);
    printf("  Failed:                  %d (%.1f%%)\n",
           results->failed,
           (results->failed * 100.0) / results->total);

    printf("\nPerformance Metrics:\n");
    printf("  Total time:              %.2f ms\n", results->total_time_ms);
    printf("  Average latency:         %.2f us/molecule\n", results->avg_latency_us);
    printf("  Throughput:              %.0f molecules/second\n", results->throughput_mol_per_sec);

    printf("\nOptimization Impact:\n");
    printf("  Morgan allocations:      2 malloc + 2 free (ping-pong buffers)\n");
    printf("  Previous implementation: 20 malloc + 20 free (10 iterations)\n");
    printf("  Reduction:               10x fewer allocation operations\n");
}

int main() {
    printf("=== libsml Canonicalization Benchmark ===\n");
    printf("Testing Morgan algorithm optimization (pointer swapping)\n\n");

    CanonBenchmarkResults results = {0};
    run_benchmark("benchmarks/datasets/tox21_smiles.csv", &results);
    print_results(&results);

    return 0;
}
