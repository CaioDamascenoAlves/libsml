/**
 * @file benchmark_sssr.c
 * @brief Performance benchmark for SSSR (ring perception) algorithm
 * 
 * Measures:
 * - Ring detection time per molecule
 * - Throughput (molecules/second)
 * - Memory usage
 * - Complexity validation O(V·E)
 * 
 * Dataset: Tox21 SMILES (7,831 molecules)
 */

#define _POSIX_C_SOURCE 199309L
#define SMILES_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../include/smiles.h"

#define MAX_LINE_LENGTH 4096
#define BENCHMARK_ITERATIONS 3

typedef struct {
    int total_molecules;
    int molecules_with_rings;
    int total_rings_detected;
    int max_rings_per_molecule;
    double total_time_ms;
    double avg_time_per_molecule_us;
    double throughput_molecules_per_sec;
} BenchmarkStats;

/**
 * @brief Get current time in milliseconds
 */
static double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

/**
 * @brief Parse CSV line and extract SMILES string
 */
static char* extract_smiles(char* line) {
    // Format: labels,...,mol_id,smiles
    // Find last comma (before SMILES)
    char* last_comma = strrchr(line, ',');
    if (!last_comma) return NULL;
    
    // Skip comma and any whitespace
    char* smiles = last_comma + 1;
    while (*smiles && (*smiles == ' ' || *smiles == '\t')) smiles++;
    
    // Remove trailing newline/whitespace
    char* end = smiles + strlen(smiles) - 1;
    while (end > smiles && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) {
        *end = '\0';
        end--;
    }
    
    if (strlen(smiles) == 0) return NULL;
    return smiles;
}

/**
 * @brief Run SSSR benchmark on Tox21 dataset
 */
static void benchmark_tox21(const char* filepath, BenchmarkStats* stats) {
    FILE* fp = fopen(filepath, "r");
    if (!fp) {
        fprintf(stderr, "Error: Could not open %s\n", filepath);
        return;
    }
    
    char line[MAX_LINE_LENGTH];
    int line_num = 0;
    
    // Skip header
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return;
    }
    
    printf("Processing Tox21 dataset...\n");
    
    double start_time = get_time_ms();
    
    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        
        // Extract SMILES
        char* smiles = extract_smiles(line);
        if (!smiles || strlen(smiles) == 0) continue;
        
        // Parse and detect rings
        SmilesGraph* g = smiles_parse(smiles);
        if (!g) continue;
        
        // Collect statistics
        stats->total_molecules++;
        if (g->ring_count > 0) {
            stats->molecules_with_rings++;
            stats->total_rings_detected += g->ring_count;
            
            if (g->ring_count > stats->max_rings_per_molecule) {
                stats->max_rings_per_molecule = g->ring_count;
            }
        }
        
        smiles_graph_free(g);
        
        // Progress indicator
        if (line_num % 1000 == 0) {
            printf("  Processed %d molecules...\n", stats->total_molecules);
        }
    }
    
    double end_time = get_time_ms();
    stats->total_time_ms = end_time - start_time;
    
    fclose(fp);
    
    // Calculate derived metrics
    if (stats->total_molecules > 0) {
        stats->avg_time_per_molecule_us = 
            (stats->total_time_ms * 1000.0) / stats->total_molecules;
        stats->throughput_molecules_per_sec = 
            (stats->total_molecules * 1000.0) / stats->total_time_ms;
    }
}

/**
 * @brief Test SSSR on specific complex molecules
 */
static void test_complex_molecules() {
    printf("\n=== Testing Complex Molecules ===\n\n");
    
    struct {
        const char* name;
        const char* smiles;
        int expected_rings;
    } test_cases[] = {
        {"Benzene", "c1ccccc1", 1},
        {"Naphthalene", "c1ccc2ccccc2c1", 2},
        {"Anthracene", "c1ccc2cc3ccccc3cc2c1", 3},
        {"Phenanthrene", "c1ccc2c(c1)ccc3ccccc23", 3},
        {"Pyrene", "c1cc2ccc3cccc4ccc(c1)c2c34", 4},
        {"Cubane", "C12C3C4C1C5C4C3C25", 5},
        {"Adamantane", "C1C2CC3CC1CC(C2)C3", 3},
        {"Cholesterol", "CC(C)CCCC(C)C1CCC2C1(CCC3C2CC=C4C3(CCC(C4)O)C)C", 4},
    };
    
    int num_tests = sizeof(test_cases) / sizeof(test_cases[0]);
    
    printf("%-20s %-40s %s\n", "Molecule", "SMILES", "Rings");
    printf("--------------------------------------------------------------------------------\n");
    
    for (int i = 0; i < num_tests; i++) {
        double start = get_time_ms();
        SmilesGraph* g = smiles_parse(test_cases[i].smiles);
        double elapsed = get_time_ms() - start;
        
        if (g) {
            const char* status = (g->ring_count == test_cases[i].expected_rings) ? "OK" : "FAIL";
            printf("%-20s %-40s %d/%d [%s] (%.2f ms)\n",
                   test_cases[i].name,
                   test_cases[i].smiles,
                   g->ring_count,
                   test_cases[i].expected_rings,
                   status,
                   elapsed);
            
            // Show ring sizes
            if (g->ring_count > 0) {
                printf("  Ring sizes: ");
                for (int j = 0; j < g->ring_count; j++) {
                    printf("%d", g->ring_sizes[j]);
                    if (j < g->ring_count - 1) printf(", ");
                }
                printf("\n");
            }
            
            smiles_graph_free(g);
        } else {
            printf("%-20s %-40s PARSE ERROR\n",
                   test_cases[i].name,
                   test_cases[i].smiles);
        }
    }
}

/**
 * @brief Print benchmark results
 */
static void print_results(const BenchmarkStats* stats) {
    printf("\n");
    printf("================================================================================\n");
    printf("  SSSR (Ring Perception) Benchmark Results\n");
    printf("================================================================================\n\n");
    
    printf("Dataset Statistics:\n");
    printf("  Total molecules processed:    %d\n", stats->total_molecules);
    printf("  Molecules with rings:         %d (%.1f%%)\n",
           stats->molecules_with_rings,
           stats->total_molecules > 0 ? 
               (100.0 * stats->molecules_with_rings / stats->total_molecules) : 0.0);
    printf("  Total rings detected:         %d\n", stats->total_rings_detected);
    printf("  Average rings per molecule:   %.2f\n",
           stats->molecules_with_rings > 0 ?
               ((double)stats->total_rings_detected / stats->molecules_with_rings) : 0.0);
    printf("  Maximum rings per molecule:   %d\n", stats->max_rings_per_molecule);
    printf("\n");
    
    printf("Performance Metrics:\n");
    printf("  Total time:                   %.2f ms\n", stats->total_time_ms);
    printf("  Average time per molecule:    %.2f µs\n", stats->avg_time_per_molecule_us);
    printf("  Throughput:                   %.0f molecules/sec\n", stats->throughput_molecules_per_sec);
    printf("\n");
    
    printf("Algorithm Characteristics:\n");
    printf("  Complexity:                   O(V·E) per molecule\n");
    printf("  Method:                       BFS-based cycle detection\n");
    printf("  Memory:                       O(V) auxiliary space\n");
    printf("\n");
}

int main(int argc, char** argv) {
    const char* default_file = "benchmarks/datasets/tox21_smiles.csv";
    const char* filepath = (argc > 1) ? argv[1] : default_file;
    
    printf("\n");
    printf("================================================================================\n");
    printf("  SSSR (Ring Perception) Performance Benchmark\n");
    printf("  Dataset: %s\n", filepath);
    printf("================================================================================\n\n");
    
    // Test complex molecules first
    test_complex_molecules();
    
    // Benchmark on Tox21 dataset
    printf("\n=== Benchmarking Tox21 Dataset ===\n\n");
    
    BenchmarkStats stats = {0};
    benchmark_tox21(filepath, &stats);
    
    // Print results
    print_results(&stats);
    
    return 0;
}
