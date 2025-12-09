/*
 * benchmark_stereochemistry.c - Benchmark parser com moléculas estereoquímicas
 *
 * Testa parsing de 1322 moléculas com centros quirais (@, @@)
 * Foco em validação de robustez com estereoquímica complexa
 */

#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LINE_LENGTH 2048

typedef struct {
    int total;
    int success;
    int failed;
    int has_single_chiral;    /* Moléculas com @ */
    int has_double_chiral;    /* Moléculas com @@ */
    int has_both_chiral;      /* Moléculas com @ e @@ */
    double total_time_ms;
    double avg_latency_us;
    double throughput_mol_per_sec;
} StereoBenchmarkResults;

int count_occurrences(const char* str, const char* pattern) {
    int count = 0;
    const char* pos = str;
    size_t pattern_len = strlen(pattern);

    while ((pos = strstr(pos, pattern)) != NULL) {
        count++;
        pos += pattern_len;
    }
    return count;
}

void analyze_stereochemistry(const char* smiles, StereoBenchmarkResults* results) {
    int single = count_occurrences(smiles, "@") - count_occurrences(smiles, "@@") * 2;
    int double_count = count_occurrences(smiles, "@@");

    if (single > 0) results->has_single_chiral++;
    if (double_count > 0) results->has_double_chiral++;
    if (single > 0 && double_count > 0) results->has_both_chiral++;
}

void run_benchmark(const char* filename, StereoBenchmarkResults* results) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return;
    }

    char line[MAX_LINE_LENGTH];
    memset(results, 0, sizeof(StereoBenchmarkResults));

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

        /* Analyze stereochemistry markers */
        analyze_stereochemistry(smiles, results);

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

    if (results->total > 0) {
        results->avg_latency_us = (results->total_time_ms * 1000.0) / results->total;
        results->throughput_mol_per_sec = (results->success / results->total_time_ms) * 1000.0;
    }

    fclose(file);
}

void print_results(StereoBenchmarkResults* results) {
    printf("\n=== Stereochemistry Benchmark Results ===\n\n");

    printf("Dataset Statistics:\n");
    printf("  Total molecules:         %d\n", results->total);
    printf("  Successfully parsed:     %d (%.1f%%)\n",
           results->success,
           (results->success * 100.0) / results->total);
    printf("  Failed to parse:         %d (%.1f%%)\n",
           results->failed,
           (results->failed * 100.0) / results->total);

    printf("\nStereochemistry Analysis:\n");
    printf("  Single chiral (@):       %d (%.1f%%)\n",
           results->has_single_chiral,
           (results->has_single_chiral * 100.0) / results->total);
    printf("  Double chiral (@@):      %d (%.1f%%)\n",
           results->has_double_chiral,
           (results->has_double_chiral * 100.0) / results->total);
    printf("  Both @ and @@:           %d (%.1f%%)\n",
           results->has_both_chiral,
           (results->has_both_chiral * 100.0) / results->total);

    printf("\nPerformance Metrics:\n");
    printf("  Total time:              %.2f ms\n", results->total_time_ms);
    printf("  Average latency:         %.2f us/molecule\n", results->avg_latency_us);
    printf("  Throughput:              %.0f molecules/second\n", results->throughput_mol_per_sec);

    printf("\nRobustness Assessment:\n");
    if (results->success == results->total) {
        printf("  Status: EXCELLENT - 100%% success with complex stereochemistry\n");
    } else if (results->success >= results->total * 0.99) {
        printf("  Status: GOOD - >99%% success rate\n");
    } else if (results->success >= results->total * 0.95) {
        printf("  Status: ACCEPTABLE - >95%% success rate\n");
    } else {
        printf("  Status: NEEDS IMPROVEMENT - <95%% success rate\n");
    }
}

int main() {
    printf("=== libsml Stereochemistry Benchmark ===\n");
    printf("Testing SMILES parser with chiral molecules (@, @@)\n\n");

    StereoBenchmarkResults results = {0};
    run_benchmark("libsml-git/tests/datasets/tox21_stereochemistry.csv", &results);
    print_results(&results);

    return 0;
}
