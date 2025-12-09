/**
 * @file debug_naphthalene_detailed.c
 * @brief Deep investigation of naphthalene parsing failure
 * 
 * PROBLEM: Naphthalene "c1ccc2ccccc2c1" returns NULL from smiles_parse()
 * CAUSE: Unknown - investigating ring closures in fused aromatic systems
 * 
 * Investigation Strategy:
 * 1. Test alternative SMILES notations
 * 2. Add verbose logging to parser
 * 3. Check ring closure handling
 * 4. Verify bond order assignment for lowercase atoms
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_BLUE    "\033[0;34m"
#define COLOR_RESET   "\033[0m"

void test_smiles_variant(const char* smiles, const char* description) {
    printf("\n%s=== Testing: %s ===%s\n", COLOR_BLUE, description, COLOR_RESET);
    printf("SMILES: %s\n", smiles);
    
    SmilesGraph* g = smiles_parse(smiles);
    
    if (!g) {
        printf("%s[FAIL]%s Parse returned NULL\n", COLOR_RED, COLOR_RESET);
        printf("Possible causes:\n");
        printf("  - Ring closure number conflict\n");
        printf("  - Invalid bond order\n");
        printf("  - Valence validation failure\n");
        printf("  - Memory allocation failure\n");
        return;
    }
    
    printf("%s[OK]%s Parse successful!\n", COLOR_GREEN, COLOR_RESET);
    printf("Atoms: %d\n", g->num_atoms);
    printf("Edges: %d\n", g->num_edges);
    
    // Print atom details
    printf("\nAtom details:\n");
    for (int i = 0; i < g->num_atoms; i++) {
        char atom_symbol = '?';
        switch (g->atoms[i].type) {
            case SMILES_ATOM_C: atom_symbol = 'C'; break;
            case SMILES_ATOM_N: atom_symbol = 'N'; break;
            case SMILES_ATOM_O: atom_symbol = 'O'; break;
            case SMILES_ATOM_S: atom_symbol = 'S'; break;
            default: atom_symbol = '?';
        }
        printf("  Atom %d: %c (aromatic: %d)\n", 
               i, atom_symbol, g->atoms[i].is_aromatic);
    }
    
    // Print bond details (CSR format)
    printf("\nBond details (CSR format):\n");
    for (int i = 0; i < g->num_atoms; i++) {
        for (int j = g->row_ptr[i]; j < g->row_ptr[i+1]; j++) {
            int neighbor = g->col_indices[j];
            const char* bond_type = "?";
            switch (g->bond_types[j]) {
                case SMILES_BOND_SINGLE: bond_type = "single"; break;
                case SMILES_BOND_DOUBLE: bond_type = "double"; break;
                case SMILES_BOND_TRIPLE: bond_type = "triple"; break;
                case SMILES_BOND_AROMATIC: bond_type = "aromatic"; break;
                default: bond_type = "unknown";
            }
            printf("  %d -> %d (%s)\n", i, neighbor, bond_type);
        }
    }
    
    // Test ring detection
    printf("\n%sTesting ring detection...%s\n", COLOR_YELLOW, COLOR_RESET);
    if (smiles_detect_rings(g)) {
        printf("%s[OK]%s Rings detected: %d\n", COLOR_GREEN, COLOR_RESET, g->ring_count);
        for (int i = 0; i < g->ring_count; i++) {
            printf("  Ring %d: size %d\n", i, g->ring_sizes[i]);
        }
    } else {
        printf("%s[FAIL]%s Ring detection failed\n", COLOR_RED, COLOR_RESET);
    }
    
    // Test aromaticity
    printf("\n%sTesting aromaticity detection...%s\n", COLOR_YELLOW, COLOR_RESET);
    if (smiles_detect_aromaticity(g)) {
        printf("%s[OK]%s Aromaticity detection successful\n", COLOR_GREEN, COLOR_RESET);
        int aromatic_count = 0;
        for (int i = 0; i < g->num_atoms; i++) {
            if (g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE) {
                aromatic_count++;
            }
        }
        printf("  Aromatic atoms: %d/%d\n", aromatic_count, g->num_atoms);
    } else {
        printf("%s[FAIL]%s Aromaticity detection failed\n", COLOR_RED, COLOR_RESET);
    }
    
    smiles_graph_free(g);
}

int main() {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║  NAPHTHALENE PARSING - DEEP INVESTIGATION                ║\n");
    printf("╚═══════════════════════════════════════════════════════════╝\n");
    
    // Test 1: Standard notation (FAILING)
    test_smiles_variant("c1ccc2ccccc2c1", "Standard naphthalene notation");
    
    // Test 2: Explicit fusion (alternative)
    test_smiles_variant("c1ccc2c(c1)cccc2", "Explicit fusion point");
    
    // Test 3: Different numbering
    test_smiles_variant("c1cccc2ccccc12", "Alternative ring numbering");
    
    // Test 4: With explicit bonds
    test_smiles_variant("c1:c:c:c2:c:c:c:c:c2:c1", "Explicit aromatic bonds");
    
    // Test 5: Simplified single ring (should work)
    test_smiles_variant("c1ccccc1", "Benzene (control - should work)");
    
    // Test 6: Two separate benzenes (should work)
    test_smiles_variant("c1ccccc1.c1ccccc1", "Two disconnected benzenes");
    
    // Test 7: Biphenyl (bridge, not fusion)
    test_smiles_variant("c1ccc(cc1)c2ccccc2", "Biphenyl (bridge)");
    
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════╗\n");
    printf("║  INVESTIGATION COMPLETE                                   ║\n");
    printf("╚═══════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    return 0;
}
