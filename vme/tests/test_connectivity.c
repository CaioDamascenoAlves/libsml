#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/vme_connectivity.h"

void test_simple_chain() {
    // CCC (propane): 3 atoms, 2 bonds
    const char* smiles = "CCC";
    int atom_count = 3;

    uint32_t row_ptr[4] = {0}; // atom_count + 1
    uint32_t col_idx[100] = {0};

    int edges = vme_swar_extract_bonds(smiles, strlen(smiles), atom_count, 0, row_ptr, col_idx, 100);

    printf("Test: Simple Chain (CCC)\n");
    printf("  Edges found: %d (expected 4: 0-1, 1-0, 1-2, 2-1)\n", edges);
    printf("  Row pointers: [%u, %u, %u, %u]\n", row_ptr[0], row_ptr[1], row_ptr[2], row_ptr[3]);

    // Expected CSR:
    // Atom 0: neighbors = [1]       -> row_ptr[0]=0, row_ptr[1]=1
    // Atom 1: neighbors = [0, 2]    -> row_ptr[1]=1, row_ptr[2]=3
    // Atom 2: neighbors = [1]       -> row_ptr[2]=3, row_ptr[3]=4

    assert(edges == 4);
    assert(row_ptr[0] == 0);
    assert(row_ptr[1] == 1);
    assert(row_ptr[2] == 3);
    assert(row_ptr[3] == 4);

    printf("  ✓ PASS\n\n");
}

void test_branch() {
    // CC(C)C (isobutane): 4 atoms, branched
    const char* smiles = "CC(C)C";
    int atom_count = 4;

    uint32_t row_ptr[5] = {0};
    uint32_t col_idx[100] = {0};

    int edges = vme_swar_extract_bonds(smiles, strlen(smiles), atom_count, 0, row_ptr, col_idx, 100);

    printf("Test: Branch CC(C)C\n");
    printf("  Edges found: %d (expected 6: 3 bonds × 2 directions)\n", edges);
    printf("  Row pointers: [%u, %u, %u, %u, %u]\n",
           row_ptr[0], row_ptr[1], row_ptr[2], row_ptr[3], row_ptr[4]);

    // Structure: 0-1-2(-3)
    //                |
    //                3
    // Bonds: 0-1, 1-2, 1-3 (3 bonds, 6 directed edges)

    assert(edges == 6);
    assert(row_ptr[4] == 6); // Total edges

    printf("  ✓ PASS\n\n");
}

void test_ring() {
    // C1CCC1 (cyclobutane): 4 atoms, 4 bonds (ring)
    const char* smiles = "C1CCC1";
    int atom_count = 4;

    uint32_t row_ptr[5] = {0};
    uint32_t col_idx[100] = {0};

    int edges = vme_swar_extract_bonds(smiles, strlen(smiles), atom_count, 0, row_ptr, col_idx, 100);

    printf("Test: Ring C1CCC1\n");
    printf("  Edges found: %d (expected 8: 4 bonds × 2 directions)\n", edges);
    printf("  Row pointers: [%u, %u, %u, %u, %u]\n",
           row_ptr[0], row_ptr[1], row_ptr[2], row_ptr[3], row_ptr[4]);

    // Structure: 0-1-2-3-0 (cycle)
    // Bonds: 0-1, 1-2, 2-3, 3-0 (4 bonds, 8 directed edges)

    assert(edges == 8);
    assert(row_ptr[4] == 8);

    // Each atom should have exactly 2 neighbors
    for (int i = 0; i < atom_count; i++) {
        int degree = row_ptr[i+1] - row_ptr[i];
        assert(degree == 2);
    }

    printf("  ✓ PASS\n\n");
}

void test_benzene() {
    // c1ccccc1 (benzene aromatic): 6 atoms, 6 bonds
    const char* smiles = "c1ccccc1";
    int atom_count = 6;

    uint32_t row_ptr[7] = {0};
    uint32_t col_idx[100] = {0};

    int edges = vme_swar_extract_bonds(smiles, strlen(smiles), atom_count, 0, row_ptr, col_idx, 100);

    printf("Test: Benzene c1ccccc1\n");
    printf("  Edges found: %d (expected 12: 6 bonds × 2 directions)\n", edges);

    assert(edges == 12);
    assert(row_ptr[6] == 12);

    printf("  ✓ PASS\n\n");
}

int main() {
    printf("=== VME Connectivity Extraction Tests ===\n\n");

    test_simple_chain();
    test_branch();
    test_ring();
    test_benzene();

    printf("All tests passed! ✓\n");
    return 0;
}
