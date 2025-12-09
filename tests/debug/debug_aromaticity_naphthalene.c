/**
 * @file debug_aromaticity_naphthalene.c  
 * @brief Debug aromaticity detection for naphthalene
 */

#include <stdio.h>
#include <stdlib.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_CYAN    "\033[0;36m"
#define COLOR_RESET   "\033[0m"

int main() {
    printf("\n%s=== Naphthalene Aromaticity Detection Debug ===%s\n", COLOR_CYAN, COLOR_RESET);
    
    const char* smiles = "c1ccc2ccccc2c1";
    printf("SMILES: %s\n\n", smiles);
    
    SmilesGraph* g = smiles_parse(smiles);
    
    if (!g) {
        printf("%s[FAIL]%s Parse failed\n", COLOR_RED, COLOR_RESET);
        return 1;
    }
    
    printf("%s[OK]%s Parsed: %d atoms, %d edges\n\n", 
           COLOR_GREEN, COLOR_RESET, g->num_atoms, g->num_edges);
    
    // Detect rings
    if (!smiles_detect_rings(g)) {
        printf("%s[FAIL]%s Ring detection failed\n", COLOR_RED, COLOR_RESET);
        smiles_graph_free(g);
        return 1;
    }
    
    printf("%s=== Ring Detection ===%s\n", COLOR_YELLOW, COLOR_RESET);
    printf("Rings found: %d\n", g->ring_count);
    
    for (int i = 0; i < g->ring_count; i++) {
        printf("  Ring %d: size %d, atoms [", i, g->ring_sizes[i]);
        for (int j = 0; j < g->ring_sizes[i]; j++) {
            printf("%d%s", g->ring_atoms[i][j], 
                   j < g->ring_sizes[i]-1 ? ", " : "");
        }
        printf("]\n");
    }
    printf("\n");
    
    // Detect aromaticity
    if (!smiles_detect_aromaticity(g)) {
        printf("%s[FAIL]%s Aromaticity detection failed\n", COLOR_RED, COLOR_RESET);
        smiles_graph_free(g);
        return 1;
    }
    
    printf("%s=== Aromaticity Status ===%s\n", COLOR_YELLOW, COLOR_RESET);
    int aromatic_count = 0;
    for (int i = 0; i < g->num_atoms; i++) {
        const char* status = "non-aromatic";
        if (g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE) {
            status = "AROMATIC";
            aromatic_count++;
        }
        printf("  Atom %d: %s\n", i, status);
    }
    
    printf("\n%sSummary: %d/%d atoms are aromatic%s\n", 
           aromatic_count == 10 ? COLOR_GREEN : COLOR_RED,
           aromatic_count, g->num_atoms, COLOR_RESET);
    
    if (aromatic_count == 10) {
        printf("%s[PASS]%s All atoms correctly detected as aromatic!\n", 
               COLOR_GREEN, COLOR_RESET);
    } else {
        printf("%s[FAIL]%s Expected 10 aromatic atoms, got %d\n", 
               COLOR_RED, COLOR_RESET, aromatic_count);
    }
    
    smiles_graph_free(g);
    printf("\n");
    return 0;
}
