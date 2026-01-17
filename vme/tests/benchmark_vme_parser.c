/**
 * Benchmark: End-to-End Parsing + CSR Construction
 *
 * Measures performance of vme_parse_with_connectivity() which wraps
 * the scalar smiles.h parser and outputs VME-compatible CSR structures.
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/vme_parser.h"

// Ibuprofen, Aspirin, Benzene
const char* TEST_STRING = "CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O\nCC(=O)Oc1ccccc1C(=O)O\nc1ccccc1\n";
#define MOLECULES_PER_ITERATION 3
#define ITERATIONS 340000 // Total ~1M molecules

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main() {
    printf("=== VME Parser End-to-End Benchmark ===\n\n");

    // Pre-allocate large buffers to avoid measuring malloc overhead for every call
    // (In a real scenario, we would reuse buffers anyway)
    int max_atoms = 1000;
    int max_edges = 2000;
    
    int32_t* atoms = (int32_t*)malloc(max_atoms * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((max_atoms + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(max_edges * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(max_edges * sizeof(uint8_t));

    if (!atoms || !row_ptr || !col_idx || !bond_types) {
        printf("Error: Failed to allocate buffers\n");
        return 1;
    }

    printf("Test molecules:\n");
    printf("1. Ibuprofen\n2. Aspirin\n3. Benzene\n\n");
    
    long total_molecules = (long)ITERATIONS * MOLECULES_PER_ITERATION;
    printf("Total molecules to parse: %ld\n", total_molecules);

    // Warm-up
    printf("Warming up...\n");
    const char* ptr = TEST_STRING;
    while (ptr && *ptr != '\0') {
        VmeMoleculeMeta meta = {0};
        ptr = vme_parse_with_connectivity(
            ptr, atoms, row_ptr, col_idx, bond_types, &meta,
            0, 0, max_atoms, max_edges
        );
    }

    // Benchmark
    printf("Running benchmark...\n");
    double start = get_time_ms();
    
    for (int i = 0; i < ITERATIONS; i++) {
        ptr = TEST_STRING;
        while (ptr && *ptr != '\0') {
            VmeMoleculeMeta meta = {0};
            // Note: In this synthetic benchmark we overwrite the buffer 
            // over and over, effectively testing throughput of the parser
            // without memory bandwidth limits of writing to huge arrays.
            ptr = vme_parse_with_connectivity(
                ptr, atoms, row_ptr, col_idx, bond_types, &meta,
                0, 0, max_atoms, max_edges
            );
        }
    }
    
    double elapsed_ms = get_time_ms() - start;
    double seconds = elapsed_ms / 1000.0;
    double mol_per_sec = total_molecules / seconds;

    // Results
    printf("\nResults:\n");
    printf("--------\n");
    printf("Time:        %.2f ms\n", elapsed_ms);
    printf("Throughput:  %.2f M molecules/s\n", mol_per_sec / 1000000.0);
    printf("             %.0f molecules/s\n", mol_per_sec);

    if (mol_per_sec > 500000) {
        printf("\nSUCCESS: Target >500K mol/s met!\n");
    } else {
        printf("\nWARNING: Target >500K mol/s NOT met.\n");
    }

    free(atoms);
    free(row_ptr);
    free(col_idx);
    free(bond_types);

    return 0;
}
