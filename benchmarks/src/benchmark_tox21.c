/*
 * benchmark_tox21.c - Benchmark parser com dataset Tox21
 *
 * Testa parsing de 7831 moleculas reais
 * Mede throughput, latencia e taxa de sucesso
 */

#define SMILES_IMPLEMENTATION
#include "include/smiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LINE_LENGTH 1024

typedef struct {
    int total;
    int success;
    int failed;
    double total_time_ms;
    double avg_latency_us;
    double throughput_mol_per_sec;
} BenchmarkResults;

void run_benchmark(const char* filename, BenchmarkResults* results) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return;
    }

    char line[MAX_LINE_LENGTH];
    results->total = 0;
    results->success = 0;
    results->failed = 0;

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

        /* Try to parse */
        SmilesGraph* graph = smiles_parse(smiles);
        if (graph && graph->num_atoms > 0) {
            results->success++;
            smiles_graph_free(graph);
        } else {
            results->failed++;
            if (graph) smiles_graph_free(graph);
        }
    }

    clock_t end = clock();
    results->total_time_ms = ((double)(end - start) / CLOCKS_PER_SEC) * 1000.0;
    results->avg_latency_us = (results->total_time_ms * 1000.0) / results->total;
    results->throughput_mol_per_sec = (results->success / results->total_time_ms) * 1000.0;

    fclose(file);
}

void print_results(BenchmarkResults* results) {
    printf("\n=== Tox21 Benchmark Results ===\n\n");
    printf("Dataset Statistics:\n");
    printf("  Total molecules:    %d\n", results->total);
    printf("  Successfully parsed: %d (%.1f%%)\n",
           results->success,
           (results->success * 100.0) / results->total);
    printf("  Failed to parse:    %d (%.1f%%)\n",
           results->failed,
           (results->failed * 100.0) / results->total);

    printf("\nPerformance Metrics:\n");
    printf("  Total time:         %.2f ms\n", results->total_time_ms);
    printf("  Average latency:    %.2f us/molecule\n", results->avg_latency_us);
    printf("  Throughput:         %.0f molecules/second\n", results->throughput_mol_per_sec);

    printf("\nComparison with targets:\n");
    printf("  Target throughput:  >1,000,000 mol/s\n");
    printf("  Current throughput: %.0f mol/s\n", results->throughput_mol_per_sec);
    if (results->throughput_mol_per_sec > 1000000) {
        printf("  Status: TARGET ACHIEVED!\n");
    } else {
        printf("  Status: %.1fx slower than target\n",
               1000000.0 / results->throughput_mol_per_sec);
    }
}

int main() {
    printf("=== libsml Tox21 Benchmark ===\n");
    printf("Testing SMILES parser with real-world dataset\n\n");

    BenchmarkResults results = {0};
    run_benchmark("benchmarks/datasets/tox21_smiles.csv", &results);
    print_results(&results);

    return 0;
}
