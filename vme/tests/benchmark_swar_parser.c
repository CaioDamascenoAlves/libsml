/**
 * Benchmark: SWAR Parser Connectivity Extraction
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/vme_connectivity.h"

// Ibuprofen, Aspirin, Benzene
const char* TEST_STRING = "CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O\nCC(=O)Oc1ccccc1C(=O)O\nc1ccccc1\n";
#define MOLECULES_PER_ITERATION 3
#define ITERATIONS 3400000 // Total ~10M molecules

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main() {
    printf("=== SWAR Connectivity Benchmark ===\n\n");

    int max_atoms = 1000;
    int max_edges = 2000;
    
    // Large buffers reused
    int32_t* atoms = (int32_t*)malloc(max_atoms * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((max_atoms + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(max_edges * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(max_edges * sizeof(uint8_t));

    long total_molecules = (long)ITERATIONS * MOLECULES_PER_ITERATION;
    printf("Parsing %ld molecules...\n", total_molecules);

    // Warm-up
    const char* ptr = TEST_STRING;
    while (ptr && *ptr != '\0') {
        VmeMoleculeMeta meta = {0};
        ptr = vme_swar_extract_bonds(
            ptr, atoms, row_ptr, col_idx, bond_types, &meta,
            0, 0, max_atoms, max_edges
        );
    }

    // Benchmark
    double start = get_time_ms();
    
    for (int i = 0; i < ITERATIONS; i++) {
        ptr = TEST_STRING;
        while (ptr && *ptr != '\0') {
            VmeMoleculeMeta meta = {0};
            ptr = vme_swar_extract_bonds(
                ptr, atoms, row_ptr, col_idx, bond_types, &meta,
                0, 0, max_atoms, max_edges
            );
        }
    }
    
    double elapsed_ms = get_time_ms() - start;
    double seconds = elapsed_ms / 1000.0;
    double mol_per_sec = total_molecules / seconds;

    printf("\nResults:\n");
    printf("--------\n");
    printf("Time:        %.2f ms\n", elapsed_ms);
    printf("Throughput:  %.2f M molecules/s\n", mol_per_sec / 1000000.0);
    printf("             %.0f molecules/s\n", mol_per_sec);

    if (mol_per_sec > 15000000) {
        printf("\nSUCCESS: Target >15M mol/s met!\n");
    } else {
        printf("\nWARNING: Target >15M mol/s NOT met.\n");
    }

    free(atoms);
    free(row_ptr);
    free(col_idx);
    free(bond_types);

    return 0;
}
