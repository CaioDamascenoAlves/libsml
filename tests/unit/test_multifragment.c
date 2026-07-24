/**
 * @file test_multifragment.c
 * @brief Unit tests for multi-fragment SMILES ('.' disconnected-component separator).
 *
 * Root cause: the main parse loop treated SMILES_TOKEN_DOT like EOF, silently
 * truncating the graph to the first fragment (e.g. "CCO.Cl" parsed as "CCO").
 * These tests assert that ALL fragments are accumulated into a single graph,
 * with no bond crossing a '.' separator.
 */

#include <stdio.h>
#include <assert.h>
#include <string.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

// Test case 1: Ethanol + HCl (salt form) -- 4 heavy atoms, 2 undirected bonds
void test_ethanol_hcl() {
    printf("Test: CCO.Cl (ethanol + chloride)... ");
    SmilesGraph* g = smiles_parse_ex("CCO.Cl", SMILES_PARSE_DETECT_RINGS);
    assert(g != NULL);
    if (g->num_atoms != 4) {
        printf("FAIL: expected 4 atoms, got %d\n", g->num_atoms);
        assert(0);
    }
    // 2 undirected bonds (C-C, C-O) => 4 directed edges
    if (smiles_bond_count(g) != 4) {
        printf("FAIL: expected 4 directed edges, got %d\n", smiles_bond_count(g));
        assert(0);
    }
    smiles_graph_free(g);
    printf("OK\n");
}

// Test case 2: Sodium chloride salt -- two isolated ions, no bonds
void test_sodium_chloride() {
    printf("Test: [Na+].[Cl-] (sodium chloride)... ");
    SmilesGraph* g = smiles_parse_ex("[Na+].[Cl-]", SMILES_PARSE_DETECT_RINGS);
    assert(g != NULL);
    if (g->num_atoms != 2) {
        printf("FAIL: expected 2 atoms, got %d\n", g->num_atoms);
        assert(0);
    }
    if (smiles_bond_count(g) != 0) {
        printf("FAIL: expected 0 directed edges, got %d\n", smiles_bond_count(g));
        assert(0);
    }
    smiles_graph_free(g);
    printf("OK\n");
}

// Test case 3: Benzene + water -- 7 heavy atoms total
void test_benzene_water() {
    printf("Test: c1ccccc1.O (benzene + water)... ");
    SmilesGraph* g = smiles_parse_ex("c1ccccc1.O", SMILES_PARSE_DETECT_RINGS);
    assert(g != NULL);
    if (g->num_atoms != 7) {
        printf("FAIL: expected 7 atoms, got %d\n", g->num_atoms);
        assert(0);
    }
    smiles_graph_free(g);
    printf("OK\n");
}

// Test case 4: Acetic acid + ethylamine mixture -- 7 heavy atoms total
// (acetic acid CC(=O)O = C,C,O,O = 4 atoms; ethylamine CCN = C,C,N = 3 atoms)
void test_acetic_acid_ethylamine() {
    printf("Test: CC(=O)O.CCN (acetic acid + ethylamine)... ");
    SmilesGraph* g = smiles_parse_ex("CC(=O)O.CCN", SMILES_PARSE_DETECT_RINGS);
    assert(g != NULL);
    if (g->num_atoms != 7) {
        printf("FAIL: expected 7 atoms, got %d\n", g->num_atoms);
        assert(0);
    }
    smiles_graph_free(g);
    printf("OK\n");
}

// Control: single-fragment SMILES must still parse correctly (no regression)
void test_single_fragment_control() {
    printf("Test: CCO (single fragment control)... ");
    SmilesGraph* g = smiles_parse_ex("CCO", SMILES_PARSE_DETECT_RINGS);
    assert(g != NULL);
    if (g->num_atoms != 3) {
        printf("FAIL: expected 3 atoms, got %d\n", g->num_atoms);
        assert(0);
    }
    if (smiles_bond_count(g) != 4) {
        printf("FAIL: expected 4 directed edges, got %d\n", smiles_bond_count(g));
        assert(0);
    }
    smiles_graph_free(g);
    printf("OK\n");
}

int main() {
    printf("=== Multi-fragment SMILES Tests ('.' separator) ===\n\n");

    test_ethanol_hcl();
    test_sodium_chloride();
    test_benzene_water();
    test_acetic_acid_ethylamine();
    test_single_fragment_control();

    printf("\n=== All multi-fragment tests passed! ===\n");

    return 0;
}
