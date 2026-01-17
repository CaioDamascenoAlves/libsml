#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/vme_connectivity.h"

#include "../../include/smiles.h" // For Atom Types

void test_simple_chain() {
    printf("TEST: Parse simple chain (CCC)...\n");

    const char* input = "CCC\n";
    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    const char* next = vme_swar_extract_bonds(
        input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL);
    assert(meta.atom_count == 3);
    assert(atoms[0] == SMILES_ATOM_C);
    assert(atoms[1] == SMILES_ATOM_C);
    assert(atoms[2] == SMILES_ATOM_C);
    
    // Check edges: 0-1, 1-2 (undirected = 4 directed edges)
    // row_ptr should be cumulative: [0, 1, 3, 4]
    // Note: row_ptr[0] is always 0 (relative to base_edge_offset) if base_edge_offset is handled outside or inside
    // The previous implementation added base_edge_offset to values. Let's assume standard CSR first.
    
    // With base_edge_offset=0
    assert(row_ptr[0] == 0);
    assert(row_ptr[1] == 1); // Atom 0 connected to 1
    assert(row_ptr[2] == 3); // Atom 1 connected to 0 and 2
    assert(row_ptr[3] == 4); // Atom 2 connected to 1

    printf("  ✓ PASS\n");
}

void test_branch() {
    printf("TEST: Parse branch (CC(C)C)...\n");

    const char* input = "CC(C)C\n";
    int32_t atoms[100];
    uint32_t row_ptr[100];
    uint32_t col_idx[200];
    uint8_t bond_types[200];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds(input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200);

    assert(meta.atom_count == 4);
    // Structure: 0-1-2(-3) -> 1 is connected to 0, 2, 3.
    // Degrees: 0:1, 1:3, 2:1, 3:1.
    // row_ptr: 0, 1, 4, 5, 6
    assert(row_ptr[0] == 0);
    assert(row_ptr[1] == 1);
    assert(row_ptr[2] == 4);
    assert(row_ptr[3] == 5);
    assert(row_ptr[4] == 6);
    
    printf("  ✓ PASS\n");
}

void test_benzene() {
    printf("TEST: Parse benzene (c1ccccc1)...\n");

    const char* input = "c1ccccc1\n";
    int32_t atoms[100];
    uint32_t row_ptr[100];
    uint32_t col_idx[200];
    uint8_t bond_types[200];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds(input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200);

    assert(meta.atom_count == 6);
    // 6 atoms, 6 bonds (cycle) = 12 directed edges
    assert(row_ptr[6] == 12);
    
    // Check degrees: all 2
    for(int i=0; i<6; i++) {
        assert(row_ptr[i+1] - row_ptr[i] == 2);
    }
    
    printf("  ✓ PASS\n");
}

int main() {
    printf("=== SWAR Connectivity Tests ===\n\n");
    // test_skeleton(); 
    test_simple_chain();
    test_branch();
    test_benzene();
    return 0;
}