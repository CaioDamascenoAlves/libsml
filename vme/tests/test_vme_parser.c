/**
 * Integration Tests: VME Parser with smiles.h
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "../../include/smiles.h"
#include "../include/vme_parser.h"

void test_simple_chain() {
    printf("TEST: Parse simple chain (CCC)...\n");

    const char* input = "CCC\n";

    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    const char* next = vme_parse_with_connectivity(
        input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL); // Should succeed
    assert(meta.atom_count == 3);
    assert(atoms[0] == SMILES_ATOM_C);
    assert(atoms[1] == SMILES_ATOM_C);
    assert(atoms[2] == SMILES_ATOM_C);

    // Verify CSR structure
    // CCC has 2 bonds: 0-1, 1-2 (bidirectional = 4 edges)
    assert(row_ptr[0] == 0);
    assert(row_ptr[1] == 1); // Atom 0 has 1 neighbor
    assert(row_ptr[2] == 3); // Atom 1 has 2 neighbors
    assert(row_ptr[3] == 4); // Atom 2 has 1 neighbor

    printf("  ✓ PASS (atoms=%d, edges=%d)\n", meta.atom_count, row_ptr[meta.atom_count]);
}

void test_branch() {
    printf("TEST: Parse branched molecule (CC(C)C)...\n");

    const char* input = "CC(C)C\n";

    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    const char* next = vme_parse_with_connectivity(
        input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL);
    assert(meta.atom_count == 4);

    // Structure: 0-1-2(-3)
    // Bonds: 0-1, 1-2, 1-3 (6 directed edges)
    assert(row_ptr[4] == 6);

    printf("  ✓ PASS (atoms=%d, edges=%d)\n", meta.atom_count, row_ptr[meta.atom_count]);
}

void test_benzene() {
    printf("TEST: Parse benzene (c1ccccc1)...\n");

    const char* input = "c1ccccc1\n";

    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    const char* next = vme_parse_with_connectivity(
        input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL);
    assert(meta.atom_count == 6);

    // Benzene: 6 atoms, 6 bonds (ring), 12 directed edges
    assert(row_ptr[6] == 12);

    // Each atom should have exactly 2 neighbors
    for (int i = 0; i < 6; i++) {
        int degree = row_ptr[i + 1] - row_ptr[i];
        assert(degree == 2);
    }

    printf("  ✓ PASS (atoms=%d, edges=%d)\n", meta.atom_count, row_ptr[meta.atom_count]);
}

void test_bracket_atom() {
    printf("TEST: Parse bracket atom ([NH4+])...\n");

    const char* input = "[NH4+]\n";

    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    const char* next = vme_parse_with_connectivity(
        input, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL);
    assert(meta.atom_count == 1); // Single nitrogen atom
    assert(atoms[0] == SMILES_ATOM_N);

    // No edges (single atom)
    assert(row_ptr[0] == 0);
    assert(row_ptr[1] == 0);

    printf("  ✓ PASS (atoms=%d, edges=%d)\n", meta.atom_count, row_ptr[meta.atom_count]);
}

void test_compare_with_smiles_h() {
    printf("TEST: Compare VME output with smiles.h...\n");

    const char* smiles = "CC(C)Cc1ccccc1";

    // Parse with smiles.h
    SmilesGraph* graph = smiles_parse(smiles);
    assert(graph != NULL);

    // Parse with VME
    int32_t atoms[100] = {0};
    uint32_t row_ptr[100] = {0};
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};
    VmeMoleculeMeta meta = {0};

    char input_copy[100];
    snprintf(input_copy, sizeof(input_copy), "%s\n", smiles);

    const char* next = vme_parse_with_connectivity(
        input_copy, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 100, 200
    );

    assert(next != NULL);

    // Compare atom counts
    assert(meta.atom_count == (uint32_t)graph->num_atoms);

    // Compare atom types
    for (uint32_t i = 0; i < meta.atom_count; i++) {
        assert(atoms[i] == (int32_t)graph->atoms[i].type);
    }

    // Compare edge counts
    assert(row_ptr[meta.atom_count] == (uint32_t)graph->num_edges);

    // Compare CSR structure
    for (uint32_t i = 0; i <= meta.atom_count; i++) {
        assert(row_ptr[i] == (uint32_t)graph->row_ptr[i]);
    }

    smiles_graph_free(graph);

    printf("  ✓ PASS (perfect match with smiles.h)\n");
}

void test_multiple_molecules() {
    printf("TEST: Parse multiple molecules in batch...\n");

    const char* input = "CCC\nCC(C)C\nc1ccccc1\n";

    int32_t atoms[100] = {0};
    // uint32_t row_ptr_batch[30] = {0}; // REMOVED unused variable
    uint32_t col_idx[200] = {0};
    uint8_t bond_types[200] = {0};

    const char* ptr = input;
    int mol_count = 0;
    int global_atom_offset = 0;
    int global_edge_offset = 0;

    while (ptr && *ptr != '\0') {
        VmeMoleculeMeta meta = {0};

        // Local row_ptr for this molecule
        uint32_t local_row_ptr[20] = {0};

        ptr = vme_parse_with_connectivity(
            ptr, atoms, local_row_ptr, col_idx, bond_types, &meta,
            global_atom_offset, global_edge_offset, 100, 200
        );

        if (meta.atom_count > 0) {
            mol_count++;
            global_atom_offset += meta.atom_count;
            global_edge_offset = local_row_ptr[meta.atom_count]; // Cumulative
        }
    }

    assert(mol_count == 3);
    printf("  ✓ PASS (parsed %d molecules)\n", mol_count);
}

int main() {
    printf("=== VME Parser Integration Tests ===\n\n");

    test_simple_chain();
    test_branch();
    test_benzene();
    test_bracket_atom();
    test_compare_with_smiles_h();
    test_multiple_molecules();

    printf("\n=================================\n");
    printf("All integration tests passed! ✓\n");
    printf("=================================\n");

    return 0;
}
