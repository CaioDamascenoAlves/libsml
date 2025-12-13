/*
 * benchmark_suite.c - Comprehensive benchmark suite for libsml
 * 
 * Measures performance at 4 different validation levels:
 *   1. Syntax Only
 *   2. +Valence
 *   3. +SSSR
 *   4. +Aromaticity
 */

#define SMILES_IMPLEMENTATION
#include "include/smiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define DATASET_PATH "benchmarks/datasets/tox21_smiles.csv"
#define MAX_SMILES_LEN 2048
#define NUM_ITERATIONS 10
#define WARMUP_ITERATIONS 3

typedef struct {
    char** smiles;
    int count;
} SmilesDataset;

typedef struct {
    double min;
    double max;
    double mean;
    double stddev;
} BenchmarkStats;

SmilesDataset load_dataset(const char* path) {
    FILE* fp = fopen(path, "r");
    if (!fp) {
        perror("Failed to open dataset");
        exit(1);
    }

    SmilesDataset dataset = {0};
    dataset.smiles = malloc(sizeof(char*) * 10000); // Initial capacity
    
    char line[MAX_SMILES_LEN];
    while (fgets(line, sizeof(line), fp)) {
        // Assume SMILES is the last column in a CSV
        char* smiles_str = strrchr(line, ',');
        if (smiles_str) {
            smiles_str++; // Move past the comma
            // Trim newline
            smiles_str[strcspn(smiles_str, "\r\n")] = 0;
            dataset.smiles[dataset.count++] = strdup(smiles_str);
        }
    }

    fclose(fp);
    return dataset;
}

void free_dataset(SmilesDataset* dataset) {
    for (int i = 0; i < dataset->count; i++) {
        free(dataset->smiles[i]);
    }
    free(dataset->smiles);
}

typedef struct {
    char level_name[64];
    double throughput;
    double latency;
    double coverage;
} BenchmarkResult;

BenchmarkResult run_benchmark_level(const char* level_name, SmilesParseFlags flags, const SmilesDataset* dataset, bool json_output) {
    double timings[NUM_ITERATIONS];
    long total_mols_parsed = 0;

    for (int i = 0; i < NUM_ITERATIONS + WARMUP_ITERATIONS; i++) {
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);

        long parsed_count = 0;
        for (int j = 0; j < dataset->count; j++) {
            SmilesGraph* g = smiles_parse_ex(dataset->smiles[j], flags);
            if (g) {
                parsed_count++;
                smiles_graph_free(g);
            }
        }
        
        clock_gettime(CLOCK_MONOTONIC, &end);
        double elapsed_sec = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

        if (i >= WARMUP_ITERATIONS) {
            timings[i - WARMUP_ITERATIONS] = elapsed_sec;
            total_mols_parsed += parsed_count;
        }
    }
    
    double total_time = 0;
    for(int i=0; i<NUM_ITERATIONS; i++) total_time += timings[i];
    
    BenchmarkResult result;
    strncpy(result.level_name, level_name, 64);
    result.throughput = (dataset->count * NUM_ITERATIONS) / total_time;
    result.latency = (total_time / (dataset->count * NUM_ITERATIONS)) * 1e6; // in µs
    result.coverage = 100.0 * (double)total_mols_parsed / (dataset->count * NUM_ITERATIONS);

    if (!json_output) {
        printf("--- Level: %s ---\n", level_name);
        printf("  Throughput: %.0f mol/s\n", result.throughput);
        printf("  Latency:    %.2f µs/mol\n", result.latency);
        printf("  Coverage:   %.1f%%\n", result.coverage);
    }

    return result;
}

void print_system_telemetry() {
    printf("  \"telemetry\": {\n");

    // Get CPU model from /proc/cpuinfo
    FILE* cpuinfo = fopen("/proc/cpuinfo", "r");
    if (cpuinfo) {
        char line[256];
        while (fgets(line, sizeof(line), cpuinfo)) {
            if (strncmp(line, "model name", 10) == 0) {
                char* model = strchr(line, ':') + 2;
                model[strcspn(model, "\n")] = 0; // trim newline
                printf("    \"cpu_model\": \"%s\",\n", model);
                break;
            }
        }
        fclose(cpuinfo);
    }

    // Get compiler info
    #if defined(__GNUC__)
        printf("    \"compiler\": \"gcc %d.%d.%d\",\n", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
    #else
        printf("    \"compiler\": \"unknown\",\n");
    #endif

    printf("    \"cflags\": \"-std=c99 -Wall -Wextra -pedantic -O2 -I. -O3 -march=native -DNDEBUG -flto\"\n");
    printf("  },\n");
}

void print_json_output(const BenchmarkResult* results, int num_results) {
    printf("{\n");
    printf("  \"benchmark_suite\": \"libsml\",\n");
    printf("  \"dataset\": \"%s\",\n", DATASET_PATH);
    print_system_telemetry();
    printf("  \"results\": [\n");
    for (int i = 0; i < num_results; i++) {
        printf("    {\n");
        printf("      \"level\": \"%s\",\n", results[i].level_name);
        printf("      \"throughput_mol_s\": %.0f,\n", results[i].throughput);
        printf("      \"latency_us_mol\": %.2f,\n", results[i].latency);
        printf("      \"coverage_percent\": %.1f\n", results[i].coverage);
        printf("    }%s\n", (i == num_results - 1) ? "" : ",");
    }
    printf("  ]\n");
    printf("}\n");
}

int main(int argc, char** argv) {
    // Modo de depuração para um único SMILES
    if (argc > 2 && strcmp(argv[1], "--debug") == 0) {
        const char* smiles_to_debug = argv[2];
        printf("Debugando SMILES: %s\n", smiles_to_debug);
        SmilesGraph* g = smiles_parse_ex(smiles_to_debug, SMILES_PARSE_FULL_VALIDATION);
        if (g) {
            printf("Resultado: SUCESSO\n");
            smiles_graph_free(g);
        } else {
            printf("Resultado: FALHA\n");
        }
        return 0;
    }

    bool json_output = false;
    if (argc > 1 && strcmp(argv[1], "--json") == 0) {
        json_output = true;
    }

    if (!json_output) {
        printf("========================================\n");
        printf("  libsml Comprehensive Benchmark Suite\n");
        printf("========================================\n");
        printf("Dataset: %s\n", DATASET_PATH);
        printf("Iterations: %d (after %d warmup)\n\n", NUM_ITERATIONS, WARMUP_ITERATIONS);
    }

    SmilesDataset dataset = load_dataset(DATASET_PATH);
    if (!json_output) {
        printf("Loaded %d molecules.\n\n", dataset.count);
    }

    BenchmarkResult results[4];
    results[0] = run_benchmark_level("Syntax Only", SMILES_PARSE_SYNTAX_ONLY, &dataset, json_output);
    results[1] = run_benchmark_level("Syntax + Valence", SMILES_PARSE_SYNTAX_ONLY | SMILES_PARSE_VALIDATE_VALENCE, &dataset, json_output);
    results[2] = run_benchmark_level("Syntax + Valence + SSSR", SMILES_PARSE_SYNTAX_ONLY | SMILES_PARSE_VALIDATE_VALENCE | SMILES_PARSE_DETECT_RINGS, &dataset, json_output);
    results[3] = run_benchmark_level("Full Validation", SMILES_PARSE_FULL_VALIDATION, &dataset, json_output);
    
    if (json_output) {
        print_json_output(results, 4);
    }

    free_dataset(&dataset);

    return 0;
}
