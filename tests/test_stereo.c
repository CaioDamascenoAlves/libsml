/*
 * test_stereo.c - Tests for stereochemistry validation
 */

#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

void test_parse_tetrahedral_cw() {
    printf("Testing tetrahedral CW parsing (@)...\n");

    SmilesGraph* graph = smiles_parse("N[C@](F)(Cl)Br");
    assert(graph != NULL);
    assert(graph->num_atoms == 5);

    /* Find the chiral carbon atom (should be at index 1) */
    int chiral_center_idx = -1;
    for (int i = 0; i < graph->num_atoms; i++) {
        if (graph->atoms[i].type == SMILES_ATOM_C) {
            chiral_center_idx = i;
            break;
        }
    }
    
    assert(chiral_center_idx != -1);
    assert(graph->atoms[chiral_center_idx].stereochemistry == SMILES_STEREO_TETRA_CW);

    smiles_graph_free(graph);
    printf("[OK] Tetrahedral CW parsing OK\n");
}

void test_parse_tetrahedral_ccw() {
    printf("Testing tetrahedral CCW parsing (@@)...\n");

    SmilesGraph* graph = smiles_parse("N[C@@](F)(Cl)Br");
    assert(graph != NULL);
    assert(graph->num_atoms == 5);

    /* Find the chiral carbon atom (should be at index 1) */
    int chiral_center_idx = -1;
    for (int i = 0; i < graph->num_atoms; i++) {
        if (graph->atoms[i].type == SMILES_ATOM_C) {
            chiral_center_idx = i;
            break;
        }
    }
    
    assert(chiral_center_idx != -1);
    assert(graph->atoms[chiral_center_idx].stereochemistry == SMILES_STEREO_TETRA_CCW);

    smiles_graph_free(graph);
    printf("[OK] Tetrahedral CCW parsing OK\n");
}

int main() {
    printf("========================================\n");
    printf("  libsml Stereochemistry Test Suite\n");
    printf("========================================\n\n");
    
    test_parse_tetrahedral_cw();
    test_parse_tetrahedral_ccw();
    
    printf("\n========================================\n");
    printf("  All stereochemistry tests passed!\n");
    printf("========================================\n");
    
    return 0;
}

