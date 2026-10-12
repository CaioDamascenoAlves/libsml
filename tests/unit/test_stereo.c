/*
 * test_stereo.c - Tests for stereochemistry validation
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

void test_tetrahedral_clockwise(void) {
    printf("Testing tetrahedral clockwise (@)...\n");
    
    // L-alanine: N[C@H](C)C(=O)O
    const char* smiles = "N[C@H](C)C(=O)O";
    SmilesGraph* graph = smiles_parse(smiles);
    
    assert(graph != NULL);
    assert(graph->num_atoms == 6);  // N, C (chiral), C, C, O, O
    
    // Atom 1 (C) should have clockwise stereochemistry
    assert(graph->atoms[1].stereochemistry == SMILES_STEREO_TETRA_CW);
    assert(graph->atoms[1].type == SMILES_ATOM_C);
    
    smiles_graph_free(graph);
    printf("[OK] Tetrahedral clockwise (@) OK\n");
}

void test_tetrahedral_counterclockwise(void) {
    printf("Testing tetrahedral counterclockwise (@@)...\n");
    
    // D-alanine: N[C@@H](C)C(=O)O
    const char* smiles = "N[C@@H](C)C(=O)O";
    SmilesGraph* graph = smiles_parse(smiles);
    
    assert(graph != NULL);
    assert(graph->num_atoms == 6);  // N, C (chiral), C, C, O, O
    
    // Atom 1 (C) should have counterclockwise stereochemistry
    assert(graph->atoms[1].stereochemistry == SMILES_STEREO_TETRA_CCW);
    assert(graph->atoms[1].type == SMILES_ATOM_C);
    
    smiles_graph_free(graph);
    printf("[OK] Tetrahedral counterclockwise (@@) OK\n");
}

void test_no_stereochemistry(void) {
    printf("Testing no stereochemistry...\n");
    
    // Glycine: NCC(=O)O (no chiral center)
    const char* smiles = "NCC(=O)O";
    SmilesGraph* graph = smiles_parse(smiles);
    
    assert(graph != NULL);
    assert(graph->num_atoms == 5);
    
    // All atoms should have SMILES_STEREO_NONE
    for (int i = 0; i < graph->num_atoms; i++) {
        assert(graph->atoms[i].stereochemistry == SMILES_STEREO_NONE);
    }
    
    smiles_graph_free(graph);
    printf("[OK] No stereochemistry OK\n");
}

void test_multiple_chiral_centers(void) {
    printf("Testing multiple chiral centers...\n");
    
    // L-threonine: C[C@@H](O)[C@H](N)C(=O)O
    const char* smiles = "C[C@@H](O)[C@H](N)C(=O)O";
    SmilesGraph* graph = smiles_parse(smiles);
    
    assert(graph != NULL);
    assert(graph->num_atoms == 8);  // C, C (chiral), O, C (chiral), N, C, O, O
    
    // Atom 1 (first chiral C) should have counterclockwise stereochemistry
    assert(graph->atoms[1].stereochemistry == SMILES_STEREO_TETRA_CCW);
    
    // Atom 3 (second chiral C) should have clockwise stereochemistry
    assert(graph->atoms[3].stereochemistry == SMILES_STEREO_TETRA_CW);
    
    smiles_graph_free(graph);
    printf("[OK] Multiple chiral centers OK\n");
}

void test_placeholder(void) {
    printf("Testing stereochemistry placeholder...\n");
    assert(1 == 1);
    printf("[OK] Stereochemistry placeholder OK\n");
}

int main(void) {
    printf("========================================\n");
    printf("  libsml Stereochemistry Test Suite\n");
    printf("========================================\n\n");
    
    test_tetrahedral_clockwise();
    test_tetrahedral_counterclockwise();
    test_no_stereochemistry();
    test_multiple_chiral_centers();
    test_placeholder();
    
    printf("\n========================================\n");
    printf("  All stereochemistry tests passed!\n");
    printf("========================================\n");
    
    return 0;
}
