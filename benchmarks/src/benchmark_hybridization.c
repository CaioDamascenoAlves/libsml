/**
 * @file benchmark_hybridization.c
 * @brief Benchmark overhead of atomic hybridization determination
 * @date 2025-12-09
 * 
 * Measures performance impact of hybridization calculation on Tox21 dataset.
 * Target: <1ms overhead per molecule (<5% total time)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"

#define MAX_LINE_LENGTH 1024
#define DATASET_PATH "benchmarks/datasets/tox21_smiles.csv"
#define MAX_MOLECULES 1000  // Limit for safety

/**
 * @brief Measure time in milliseconds
 */
double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

/**
 * @brief Benchmark: Parsing only (baseline)
 */
void benchmark_parsing_only(char** smiles_list, int count) {
    printf("=== Benchmark 1: Parsing Only (Baseline) ===\n");
    
    double start = get_time_ms();
    
    int success_count = 0;
    for (int i = 0; i < count; i++) {
        SmilesGraph* g = smiles_parse(smiles_list[i]);
        if (g) {
            success_count++;
            smiles_graph_free(g);
        }
    }
    
    double end = get_time_ms();
    double elapsed = end - start;
    
    printf("Molecules: %d\n", count);
    printf("Parsed:    %d\n", success_count);
    printf("Time:      %.2f ms\n", elapsed);
    printf("Per mol:   %.4f ms\n", elapsed / count);
    printf("\n");
}

/**
 * @brief Benchmark: Parsing + Hybridization
 */
void benchmark_with_hybridization(char** smiles_list, int count) {
    printf("=== Benchmark 2: Parsing + Hybridization ===\n");
    
    double start = get_time_ms();
    
    int success_count = 0;
    int total_atoms = 0;
    int sp3_count = 0, sp2_count = 0, sp_count = 0, aromatic_count = 0;
    
    for (int i = 0; i < count; i++) {
        SmilesGraph* g = smiles_parse(smiles_list[i]);
        if (g) {
            success_count++;
            
            // Detect rings and aromaticity for accurate hybridization
            smiles_detect_rings(g);
            smiles_detect_aromaticity(g);
            
            // Calculate hybridization for all atoms
            for (int j = 0; j < g->num_atoms; j++) {
                SmilesHybridization hyb = smiles_atom_hybridization(g, j);
                total_atoms++;
                
                switch (hyb) {
                    case SMILES_SP3:      sp3_count++; break;
                    case SMILES_SP2:      sp2_count++; break;
                    case SMILES_SP:       sp_count++; break;
                    case SMILES_AROMATIC: aromatic_count++; break;
                    default: break;
                }
            }
            
            smiles_graph_free(g);
        }
    }
    
    double end = get_time_ms();
    double elapsed = end - start;
    
    printf("Molecules: %d\n", count);
    printf("Parsed:    %d\n", success_count);
    printf("Atoms:     %d\n", total_atoms);
    printf("Time:      %.2f ms\n", elapsed);
    printf("Per mol:   %.4f ms\n", elapsed / count);
    printf("\n");
    
    printf("Hybridization Distribution:\n");
    printf("  sp3:      %d (%.1f%%)\n", sp3_count, 100.0 * sp3_count / total_atoms);
    printf("  sp2:      %d (%.1f%%)\n", sp2_count, 100.0 * sp2_count / total_atoms);
    printf("  sp:       %d (%.1f%%)\n", sp_count, 100.0 * sp_count / total_atoms);
    printf("  aromatic: %d (%.1f%%)\n", aromatic_count, 100.0 * aromatic_count / total_atoms);
    printf("\n");
}

/**
 * @brief Calculate overhead percentage
 */
void calculate_overhead(char** smiles_list, int count) {
    printf("=== Overhead Analysis ===\n");
    
    // Baseline: parsing only (5 runs average)
    double baseline_total = 0;
    for (int run = 0; run < 5; run++) {
        double start = get_time_ms();
        for (int i = 0; i < count; i++) {
            SmilesGraph* g = smiles_parse(smiles_list[i]);
            if (g) smiles_graph_free(g);
        }
        double end = get_time_ms();
        baseline_total += (end - start);
    }
    double baseline_avg = baseline_total / 5.0;
    
    // With hybridization (5 runs average)
    double hybrid_total = 0;
    for (int run = 0; run < 5; run++) {
        double start = get_time_ms();
        for (int i = 0; i < count; i++) {
            SmilesGraph* g = smiles_parse(smiles_list[i]);
            if (g) {
                smiles_detect_rings(g);
                smiles_detect_aromaticity(g);
                for (int j = 0; j < g->num_atoms; j++) {
                    smiles_atom_hybridization(g, j);
                }
                smiles_graph_free(g);
            }
        }
        double end = get_time_ms();
        hybrid_total += (end - start);
    }
    double hybrid_avg = hybrid_total / 5.0;
    
    double overhead = hybrid_avg - baseline_avg;
    double overhead_pct = 100.0 * overhead / baseline_avg;
    
    printf("Baseline (parsing):           %.2f ms\n", baseline_avg);
    printf("With hybridization:           %.2f ms\n", hybrid_avg);
    printf("Overhead:                     %.2f ms (%.1f%%)\n", overhead, overhead_pct);
    printf("Per molecule overhead:        %.4f ms\n", overhead / count);
    printf("\n");
    
    if (overhead_pct < 5.0) {
        printf("✓ PASS: Overhead < 5%% (target met)\n");
    } else {
        printf("✗ FAIL: Overhead >= 5%% (needs optimization)\n");
    }
}

int main(void) {
    printf("=== Atomic Hybridization Benchmark ===\n");
    printf("Dataset: %s\n\n", DATASET_PATH);
    
    // Read dataset
    FILE* f = fopen(DATASET_PATH, "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open dataset file\n");
        return 1;
    }
    
    // Skip header line
    char buffer[MAX_LINE_LENGTH];
    fgets(buffer, sizeof(buffer), f);
    
    // Count lines
    int line_count = 0;
    while (fgets(buffer, sizeof(buffer), f)) {
        if (strlen(buffer) > 1) line_count++;
    }
    rewind(f);
    fgets(buffer, sizeof(buffer), f);  // Skip header again
    
    // Allocate array
    char** smiles_list = malloc(line_count * sizeof(char*));
    
    // Read SMILES (last column)
    int count = 0;
    while (fgets(buffer, sizeof(buffer), f) && count < MAX_MOLECULES) {
        // Find last comma (SMILES is last column)
        char* smiles_start = strrchr(buffer, ',');
        if (!smiles_start) continue;
        smiles_start++;  // Skip comma
        
        // Remove newline/carriage return
        char* newline = strchr(smiles_start, '\n');
        if (newline) *newline = '\0';
        newline = strchr(smiles_start, '\r');
        if (newline) *newline = '\0';
        
        // Skip empty SMILES
        if (strlen(smiles_start) > 0) {
            smiles_list[count] = strdup(smiles_start);
            if (smiles_list[count]) {
                count++;
            }
        }
    }
    fclose(f);
    
    printf("Loaded: %d molecules\n\n", count);
    
    // Run benchmarks
    benchmark_parsing_only(smiles_list, count);
    benchmark_with_hybridization(smiles_list, count);
    calculate_overhead(smiles_list, count);
    
    // Cleanup
    for (int i = 0; i < count; i++) {
        free(smiles_list[i]);
    }
    free(smiles_list);
    
    return 0;
}
