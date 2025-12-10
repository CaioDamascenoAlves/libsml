/**
 * @file test_cip_stereochemistry.c
 * @brief Unit tests for Cahn-Ingold-Prelog (CIP) stereochemistry assignment
 * @date 2025-12-09
 * 
 * Tests R/S assignment for chiral centers and E/Z assignment for double bonds
 * using the CIP priority rules (atomic number-based).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

// Test counter
static int tests_passed = 0;
static int tests_failed = 0;

// ANSI color codes
#define COLOR_GREEN "\033[0;32m"
#define COLOR_RED "\033[0;31m"
#define COLOR_BLUE "\033[0;34m"
#define COLOR_RESET "\033[0m"

/**
 * @brief Print test result
 */
void print_test_result(const char* test_name, int passed) {
    if (passed) {
        printf(COLOR_GREEN "✓ PASS" COLOR_RESET " %s\n", test_name);
        tests_passed++;
    } else {
        printf(COLOR_RED "✗ FAIL" COLOR_RESET " %s\n", test_name);
        tests_failed++;
    }
}

/**
 * @brief Test 1: (R)-2-butanol - C[C@H](O)CC
 * 
 * Chiral center at C2 with @ (counterclockwise) configuration
 * Priority: O > C(ethyl) > C(methyl) > H
 * Expected: R configuration
 */
void test_r_2_butanol(void) {
    const char* smiles = "C[C@H](O)CC";  // (R)-2-butanol
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Assign CIP chirality
    smiles_assign_cip_chirality(g);
    
    // Chiral carbon at index 1 should be R
    SmilesCIPChirality cip = smiles_get_cip_chirality(g, 1);
    int passed = (cip == SMILES_CIP_R);
    
    print_test_result("(R)-2-butanol [C@H]", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 2: (S)-2-butanol - C[C@@H](O)CC
 * 
 * Chiral center at C2 with @@ (clockwise) configuration
 * Priority: O > C(ethyl) > C(methyl) > H
 * Expected: S configuration
 */
void test_s_2_butanol(void) {
    const char* smiles = "C[C@@H](O)CC";  // (S)-2-butanol
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Assign CIP chirality
    smiles_assign_cip_chirality(g);
    
    // Chiral carbon at index 1 should be S
    SmilesCIPChirality cip = smiles_get_cip_chirality(g, 1);
    int passed = (cip == SMILES_CIP_S);
    
    print_test_result("(S)-2-butanol [@@H]", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 3: (R)-glyceraldehyde - OC[C@H](O)C=O
 * 
 * Simplest chiral sugar (D-glyceraldehyde)
 * Priority at C2: O(aldehyde) > O(hydroxyl) > C(CH2OH) > H
 * Expected: R configuration
 */
void test_r_glyceraldehyde(void) {
    const char* smiles = "OC[C@H](O)C=O";  // (R)-glyceraldehyde
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    smiles_assign_cip_chirality(g);
    
    // Chiral carbon at index 2 should be R
    SmilesCIPChirality cip = smiles_get_cip_chirality(g, 2);
    int passed = (cip == SMILES_CIP_R);
    
    print_test_result("(R)-glyceraldehyde (D-sugar)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 4: Achiral molecule - ethanol CC(O)
 * 
 * No chiral centers (C2 has only 3 substituents)
 * Expected: NONE (achiral)
 */
void test_ethanol_achiral(void) {
    const char* smiles = "CCO";  // Ethanol
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    smiles_assign_cip_chirality(g);
    
    // No atoms should have CIP assignment
    int all_achiral = 1;
    for (int i = 0; i < g->num_atoms; i++) {
        SmilesCIPChirality cip = smiles_get_cip_chirality(g, i);
        if (cip != SMILES_CIP_NONE) {
            all_achiral = 0;
            break;
        }
    }
    
    print_test_result("Ethanol (achiral, no centers)", all_achiral);
    smiles_graph_free(g);
}

/**
 * @brief Main test runner
 */
int main(void) {
    printf(COLOR_BLUE "=== CIP Stereochemistry Tests ===" COLOR_RESET "\n\n");
    
    printf(COLOR_BLUE "--- Basic R/S Tests ---" COLOR_RESET "\n");
    test_r_2_butanol();
    test_s_2_butanol();
    test_r_glyceraldehyde();
    test_ethanol_achiral();
    
    printf("\n" COLOR_BLUE "=== Test Summary ===" COLOR_RESET "\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    printf("Total:  %d\n", tests_passed + tests_failed);
    
    return (tests_failed == 0) ? 0 : 1;
}
