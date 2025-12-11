/*
 * Benchmark: Valence Validation Performance
 *
 * Purpose: Measure overhead of valence validation on parsing performance
 *
 * Metrics:
 * - Throughput with validation (mol/s)
 * - Throughput without validation (mol/s)
 * - Overhead percentage
 * - Latency per molecule (microseconds)
 */

#define _POSIX_C_SOURCE 200809L
#define SMILES_IMPLEMENTATION
#include "include/smiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>

/* High-resolution timer */
static double get_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

/* Load SMILES from dataset */
static char** load_dataset(const char* filename, int* count) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return NULL;
    }
    
    /* Count lines */
    int n = 0;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] != '\n' && line[0] != '#') {
            n++;
        }
    }
    
    /* Allocate array */
    char** smiles = malloc(n * sizeof(char*));
    
    /* Read SMILES */
    rewind(f);
    int i = 0;
    while (fgets(line, sizeof(line), f) && i < n) {
        if (line[0] == '\n' || line[0] == '#') continue;
        
        /* Remove newline */
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        
        smiles[i] = strdup(line);
        i++;
    }
    
    fclose(f);
    *count = n;
    return smiles;
}

/* Benchmark: Parse only (no validation) */
static double benchmark_parse_only(char** smiles, int count, int iterations) {
    printf("  Parsing %d molecules x %d iterations (no validation)...\n", count, iterations);
    
    double start = get_time_ms();
    
    int success = 0;
    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 0; i < count; i++) {
            SmilesGraph* g = smiles_parse(smiles[i]);
            if (g) {
                success++;
                smiles_graph_free(g);
            }
        }
    }
    
    double end = get_time_ms();
    double elapsed_ms = end - start;
    
    printf("  Success: %d/%d (%.2f%%)\n", success, count * iterations, 
           100.0 * success / (count * iterations));
    printf("  Time: %.2f ms\n", elapsed_ms);
    
    return elapsed_ms;
}

/* Benchmark: Parse + Validate */
static double benchmark_parse_validate(char** smiles, int count, int iterations) {
    printf("  Parsing + validating %d molecules x %d iterations...\n", count, iterations);
    
    double start = get_time_ms();
    
    int success = 0;
    int valid = 0;
    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 0; i < count; i++) {
            SmilesGraph* g = smiles_parse(smiles[i]);
            if (g) {
                success++;
                if (smiles_validate_valence(g)) {
                    valid++;
                }
                smiles_graph_free(g);
            }
        }
    }
    
    double end = get_time_ms();
    double elapsed_ms = end - start;
    
    printf("  Success: %d/%d (%.2f%%)\n", success, count * iterations, 
           100.0 * success / (count * iterations));
    printf("  Valid: %d/%d (%.2f%%)\n", valid, success,
           100.0 * valid / success);
    printf("  Time: %.2f ms\n", elapsed_ms);
    
    return elapsed_ms;
}

int main() {
    printf("========================================\n");
    printf("  Valence Validation Benchmark\n");
    printf("========================================\n\n");
    
    /* Load dataset */
    int count = 0;
    char** smiles = load_dataset("benchmarks/datasets/tox21_smiles.csv", &count);
    
    if (!smiles) {
        fprintf(stderr, "Failed to load dataset\n");
        return 1;
    }
    
    printf("Dataset: Tox21\n");
    printf("Molecules: %d\n", count);
    printf("Iterations: 5\n\n");
    
    /* Warmup */
    printf("Warmup...\n");
    for (int i = 0; i < 100; i++) {
        SmilesGraph* g = smiles_parse(smiles[i % count]);
        if (g) {
            smiles_validate_valence(g);
            smiles_graph_free(g);
        }
    }
    printf("Done.\n\n");
    
    /* Benchmark 1: Parse only */
    printf("Benchmark 1: Parse Only\n");
    double time_parse = benchmark_parse_only(smiles, count, 5);
    double throughput_parse = (count * 5) / (time_parse / 1000.0);
    double latency_parse = (time_parse * 1000.0) / (count * 5);
    printf("  Throughput: %.0f mol/s (%.3f Mmol/s)\n", throughput_parse, throughput_parse / 1e6);
    printf("  Latency: %.2f µs/mol\n\n", latency_parse);
    
    /* Benchmark 2: Parse + Validate */
    printf("Benchmark 2: Parse + Validate\n");
    double time_validate = benchmark_parse_validate(smiles, count, 5);
    double throughput_validate = (count * 5) / (time_validate / 1000.0);
    double latency_validate = (time_validate * 1000.0) / (count * 5);
    printf("  Throughput: %.0f mol/s (%.3f Mmol/s)\n", throughput_validate, throughput_validate / 1e6);
    printf("  Latency: %.2f µs/mol\n\n", latency_validate);
    
    /* Analysis */
    printf("========================================\n");
    printf("  Analysis\n");
    printf("========================================\n");
    double overhead_ms = time_validate - time_parse;
    double overhead_pct = (overhead_ms / time_parse) * 100.0;
    double slowdown = throughput_parse / throughput_validate;
    
    printf("Overhead: %.2f ms (%.2f%%)\n", overhead_ms, overhead_pct);
    printf("Slowdown: %.2fx\n", slowdown);
    printf("Cost per validation: %.2f ns/mol\n", (overhead_ms * 1e6) / (count * 5));
    
    if (overhead_pct < 5.0) {
        printf("\nConclusion: Valence validation has NEGLIGIBLE overhead (<5%%)\n");
    } else if (overhead_pct < 15.0) {
        printf("\nConclusion: Valence validation has LOW overhead (<15%%)\n");
    } else {
        printf("\nConclusion: Valence validation has MODERATE overhead (>15%%)\n");
    }
    
    /* Cleanup */
    for (int i = 0; i < count; i++) {
        free(smiles[i]);
    }
    free(smiles);
    
    return 0;
}
