/**
 * @file debug_single_atom_pr.c
 * @brief Debug single atom PageRank calculation
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

int main() {
    printf("=== DEBUGGING SINGLE ATOM PAGERANK ===\n\n");
    
    // Parse single atom
    SmilesGraph* g = smiles_parse("C");
    
    if (!g) {
        printf("❌ Failed to parse 'C'\n");
        return 1;
    }
    
    printf("Graph parsed successfully:\n");
    printf("  num_atoms: %d\n", g->num_atoms);
    printf("  row_ptr[0]: %d\n", g->row_ptr[0]);
    printf("  row_ptr[1]: %d\n", g->row_ptr[1]);
    printf("  num_edges: %d\n\n", g->row_ptr[1] - g->row_ptr[0]);
    
    // Allocate PageRank array
    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    
    printf("Before PageRank:\n");
    printf("  pr[0] = %f\n\n", pr[0]);
    
    // Compute PageRank
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);
    
    printf("After PageRank:\n");
    printf("  success: %d\n", success);
    printf("  pr[0] = %.10f\n", pr[0]);
    printf("  expected: 1.0\n");
    printf("  difference: %.10e\n", fabsf(pr[0] - 1.0f));
    printf("  EPSILON: %.10e\n", 1e-5f);
    printf("\n");
    
    if (fabsf(pr[0] - 1.0f) < 1e-5f) {
        printf("✅ TEST PASSED\n");
    } else {
        printf("❌ TEST FAILED\n");
    }
    
    free(pr);
    smiles_graph_free(g);
    
    return 0;
}
