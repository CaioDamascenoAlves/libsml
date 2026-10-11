/**
 * @file test_sssr.c
 * @brief Test suite for SSSR (Smallest Set of Smallest Rings) detection
 * 
 * Methodology: Test-Driven Development (TDD)
 * Algorithm: BFS-based cycle detection for molecular graphs
 * 
 * Domain: Ring perception is critical for:
 * - Aromaticity detection (benzene, naphthalene)
 * - Drug-likeness rules (Lipinski's rule)
 * - Molecular complexity metrics
 * - Force field parameterization
 * 
 * Test cases cover:
 * - No rings (linear chains)
 * - Single rings (benzene, cyclopentane)
 * - Fused rings (naphthalene, anthracene)
 * - Bridged rings (cubane, adamantane)
 * - Spiro compounds
 */

#include <stdio.h>
#include <stdlib.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_RESET   "\033[0m"

static int failures = 0;

void print_result(const char* test_name, int passed) {
    if (!passed) failures++;
    printf("  %s[%s]%s %s\n", 
           passed ? COLOR_GREEN : COLOR_RED,
           passed ? "OK" : "FAIL",
           COLOR_RESET, test_name);
}

// ============================================================================
// TEST CASES: No Rings
// ============================================================================

void test_no_rings_linear(void) {
    // Ethanol: CCO (no rings)
    SmilesGraph* g = smiles_parse_ex("CCO", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 0);
    print_result("No rings - linear chain (CCO)", passed);
    if (g) smiles_graph_free(g);
}

void test_no_rings_branched(void) {
    // Isobutane: CC(C)C (branched, no rings)
    SmilesGraph* g = smiles_parse_ex("CC(C)C", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 0);
    print_result("No rings - branched (isobutane)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Single Rings
// ============================================================================

void test_benzene(void) {
    // Benzene: c1ccccc1 (single 6-membered ring)
    SmilesGraph* g = smiles_parse_ex("c1ccccc1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 1 && g->ring_sizes[0] == 6);
    print_result("Single ring - benzene (6 atoms)", passed);
    if (g) smiles_graph_free(g);
}

void test_cyclopentane(void) {
    // Cyclopentane: C1CCCC1 (single 5-membered ring)
    SmilesGraph* g = smiles_parse_ex("C1CCCC1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 1 && g->ring_sizes[0] == 5);
    print_result("Single ring - cyclopentane (5 atoms)", passed);
    if (g) smiles_graph_free(g);
}

void test_cyclohexane(void) {
    // Cyclohexane: C1CCCCC1 (single 6-membered ring)
    SmilesGraph* g = smiles_parse_ex("C1CCCCC1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 1 && g->ring_sizes[0] == 6);
    print_result("Single ring - cyclohexane (6 atoms)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Fused Rings (Edge-sharing)
// ============================================================================

void test_naphthalene(void) {
    // Naphthalene: c1ccc2ccccc2c1 (2 fused 6-membered rings)
    SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 2);
    print_result("Fused rings - naphthalene (2 rings)", passed);
    if (g) smiles_graph_free(g);
}

void test_anthracene(void) {
    // Anthracene: c1ccc2cc3ccccc3cc2c1 (3 fused rings)
    SmilesGraph* g = smiles_parse_ex("c1ccc2cc3ccccc3cc2c1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 3);
    print_result("Fused rings - anthracene (3 rings)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Bridged Rings
// ============================================================================

void test_bicyclo(void) {
    // Bicyclo[2.2.1]heptane (norbornane): C1CC2CCC1C2
    SmilesGraph* g = smiles_parse_ex("C1CC2CCC1C2", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 2);
    print_result("Bridged - bicyclo[2.2.1]heptane", passed);
    if (g) smiles_graph_free(g);
}

void test_cubane(void) {
    // Cubane: C12C3C4C1C5C4C3C25 (5 rings in SSSR)
    // Euler's formula: R = E - V + 1 = 12 - 8 + 1 = 5
    SmilesGraph* g = smiles_parse_ex("C12C3C4C1C5C4C3C25", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 5);
    print_result("Bridged - cubane (5 rings)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Spiro Compounds (Atom-sharing)
// ============================================================================

void test_spiro(void) {
    // Spiro[4.4]nonane: C1CCC2(C1)CCCC2
    SmilesGraph* g = smiles_parse_ex("C1CCC2(C1)CCCC2", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 2);
    print_result("Spiro - spiro[4.4]nonane (2 rings)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Edge Cases
// ============================================================================

void test_single_atom(void) {
    // Single atom: C (no rings possible)
    SmilesGraph* g = smiles_parse_ex("C", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 0);
    print_result("Edge case - single atom", passed);
    if (g) smiles_graph_free(g);
}

void test_cyclopropane(void) {
    // Cyclopropane: C1CC1 (smallest possible ring - 3 atoms)
    SmilesGraph* g = smiles_parse_ex("C1CC1", SMILES_PARSE_DETECT_RINGS);
    int passed = (g && g->ring_count == 1 && g->ring_sizes[0] == 3);
    print_result("Edge case - cyclopropane (3 atoms)", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Euler Validation
// ============================================================================

void test_euler_benzene(void) {
    // Benzene: V=6, E=6, expected R = E - V + 1 = 1
    // Note: CSR stores edges bidirectionally, so divide by 2
    SmilesGraph* g = smiles_parse_ex("c1ccccc1", SMILES_PARSE_DETECT_RINGS);
    int expected_rings = (g->num_edges / 2) - g->num_atoms + 1;
    int passed = (g && g->ring_count == expected_rings);
    print_result("Euler validation - benzene", passed);
    if (g) smiles_graph_free(g);
}

void test_euler_naphthalene(void) {
    // Naphthalene: V=10, E=11, expected R = 11 - 10 + 1 = 2
    // Note: CSR stores edges bidirectionally, so divide by 2
    SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_DETECT_RINGS);
    int expected_rings = (g->num_edges / 2) - g->num_atoms + 1;
    int passed = (g && g->ring_count == expected_rings);
    print_result("Euler validation - naphthalene", passed);
    if (g) smiles_graph_free(g);
}

// ============================================================================
// MAIN
// ============================================================================

int main(void) {
    printf("\n");
    printf("========================================\n");
    printf("  SSSR (Ring Perception) Test Suite\n");
    printf("  Methodology: TDD (Red → Green)\n");
    printf("========================================\n\n");
    
    printf("Testing molecules without rings...\n");
    test_no_rings_linear();
    test_no_rings_branched();
    test_single_atom();
    
    printf("\nTesting single rings...\n");
    test_cyclopropane();
    test_cyclopentane();
    test_cyclohexane();
    test_benzene();
    
    printf("\nTesting fused rings...\n");
    test_naphthalene();
    test_anthracene();
    
    printf("\nTesting bridged rings...\n");
    test_bicyclo();
    test_cubane();
    
    printf("\nTesting spiro compounds...\n");
    test_spiro();
    
    printf("\nTesting Euler's formula validation...\n");
    test_euler_benzene();
    test_euler_naphthalene();
    
    printf("\n========================================\n");
    printf("  All tests completed!\n");
    printf("========================================\n\n");
    
    return failures == 0 ? 0 : 1;
}
