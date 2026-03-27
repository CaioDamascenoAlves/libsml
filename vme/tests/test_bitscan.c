#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../include/vme_swar_parser.h"
#include "../include/vme_connectivity.h"

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT_EQ(a, b, msg) do { \
    tests_total++; \
    if ((a) == (b)) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s: got 0x%08X, expected 0x%08X\n", msg, (unsigned)(a), (unsigned)(b)); } \
} while(0)

void test_bitmask_simple_atoms() {
    printf("\n--- Bitmask: Simple Atoms ---\n");
    char input[33] = "CCO";
    memset(input + 3, 0, 29);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 3, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x07, "CCO atom_mask = 0b111");
    ASSERT_EQ(struct_mask, 0x00, "CCO struct_mask = 0");
}

void test_bitmask_with_branches() {
    printf("\n--- Bitmask: With Branches ---\n");
    char input[33] = "CC(C)C";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x2B, "CC(C)C atom_mask");
    ASSERT_EQ(struct_mask, 0x14, "CC(C)C struct_mask");
}

void test_bitmask_with_rings() {
    printf("\n--- Bitmask: With Rings ---\n");
    char input[33] = "C1CCC1";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x1D, "C1CCC1 atom_mask");
    ASSERT_EQ(struct_mask, 0x22, "C1CCC1 struct_mask");
}

void test_bitmask_with_bonds() {
    printf("\n--- Bitmask: With Bonds ---\n");
    char input[33] = "C=CC#C";
    memset(input + 6, 0, 26);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 6, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x2D, "C=CC#C atom_mask");
    ASSERT_EQ(struct_mask, 0x12, "C=CC#C struct_mask");
}

void test_bitmask_aromatic() {
    printf("\n--- Bitmask: Aromatic ---\n");
    char input[33] = "c1ccccc1";
    memset(input + 8, 0, 24);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 8, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask, 0x7D, "c1ccccc1 atom_mask");
    ASSERT_EQ(struct_mask, 0x82, "c1ccccc1 struct_mask");
}

void test_bitmask_bracket_atom() {
    printf("\n--- Bitmask: Bracket Atom ---\n");
    char input[33] = "[NH4+]C";
    memset(input + 7, 0, 25);

    uint32_t atom_mask = 0, struct_mask = 0;
    generate_chunk_masks(input, 7, &atom_mask, &struct_mask);

    ASSERT_EQ(atom_mask & 0x01, 0x01, "[NH4+]C bracket starts atom");
    ASSERT_EQ(atom_mask & 0x40, 0x40, "[NH4+]C has C at pos 6");
}

void test_twopass_ethanol() {
    printf("\n--- Two-Pass: Ethanol CCO ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds("CCO\n", atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 64, 128);

    tests_total++;
    if (meta.atom_count == 3) { printf("  [OK] Ethanol 3 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Ethanol atoms: got %d\n", meta.atom_count); }

    int total_edges = row_ptr[3] - row_ptr[0];
    tests_total++;
    if (total_edges == 4) { printf("  [OK] Ethanol 4 directed edges\n"); tests_passed++; }
    else { printf("  [FAIL] Ethanol edges: got %d\n", total_edges); }
}

void test_twopass_benzene() {
    printf("\n--- Two-Pass: Benzene c1ccccc1 ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds("c1ccccc1\n", atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 64, 128);

    tests_total++;
    if (meta.atom_count == 6) { printf("  [OK] Benzene 6 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Benzene atoms: got %d\n", meta.atom_count); }

    int total_edges = row_ptr[6] - row_ptr[0];
    tests_total++;
    if (total_edges == 12) { printf("  [OK] Benzene 12 directed edges\n"); tests_passed++; }
    else { printf("  [FAIL] Benzene edges: got %d\n", total_edges); }
}

void test_twopass_ibuprofen() {
    printf("\n--- Two-Pass: Ibuprofen ---\n");
    int32_t atoms[128];
    uint32_t row_ptr[129], col_idx[256];
    uint8_t bond_types[256];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds("CC(C)Cc1ccc(cc1)[C@@H](C)C(=O)O\n",
        atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 128, 256);

    tests_total++;
    if (meta.atom_count == 15) { printf("  [OK] Ibuprofen 15 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] Ibuprofen atoms: got %d\n", meta.atom_count); }
}

void test_twopass_double_bond() {
    printf("\n--- Two-Pass: Double Bond C=C ---\n");
    int32_t atoms[64];
    uint32_t row_ptr[65], col_idx[128];
    uint8_t bond_types[128];
    VmeMoleculeMeta meta = {0};

    vme_swar_extract_bonds("C=C\n", atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 64, 128);

    tests_total++;
    if (meta.atom_count == 2) { printf("  [OK] C=C 2 atoms\n"); tests_passed++; }
    else { printf("  [FAIL] C=C atoms: got %d\n", meta.atom_count); }

    tests_total++;
    if (bond_types[0] == 2) { printf("  [OK] C=C double bond type\n"); tests_passed++; }
    else { printf("  [FAIL] C=C bond type: got %d\n", bond_types[0]); }
}

int main() {
    printf("========================================\n");
    printf("  SIMD Bit-Scan Unit Tests\n");
    printf("========================================\n");

    test_bitmask_simple_atoms();
    test_bitmask_with_branches();
    test_bitmask_with_rings();
    test_bitmask_with_bonds();
    test_bitmask_aromatic();
    test_bitmask_bracket_atom();

    test_twopass_ethanol();
    test_twopass_benzene();
    test_twopass_ibuprofen();
    test_twopass_double_bond();

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");

    return tests_passed == tests_total ? 0 : 1;
}
