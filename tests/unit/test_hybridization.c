/**
 * @file test_hybridization.c
 * @brief Unit tests for atomic hybridization determination
 * @date 2025-12-09
 * 
 * Tests VSEPR-based hybridization assignment for common molecular patterns.
 * Covers sp3, sp2, sp, and aromatic sp2 hybridization states.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"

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
 * @brief Test 1: Methane (CH4) - sp3 hybridization
 * 
 * Carbon forms 4 single bonds (4 σ bonds, 0 π bonds)
 * Expected: SP3 hybridization
 */
void test_methane_sp3(void) {
    const char* smiles = "C";
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Carbon at index 0 should be sp3
    SmilesHybridization hyb = smiles_atom_hybridization(g, 0);
    int passed = (hyb == SMILES_SP3);
    
    print_test_result("Methane sp3 (C)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 2: Ethene (C2H4) - sp2 hybridization
 * 
 * Carbon forms 1 double bond + 2 single bonds (3 σ bonds, 1 π bond)
 * Expected: SP2 hybridization
 */
void test_ethene_sp2(void) {
    const char* smiles = "C=C";
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Both carbons should be sp2
    SmilesHybridization hyb0 = smiles_atom_hybridization(g, 0);
    SmilesHybridization hyb1 = smiles_atom_hybridization(g, 1);
    int passed = (hyb0 == SMILES_SP2) && (hyb1 == SMILES_SP2);
    
    print_test_result("Ethene sp2 (C=C)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 3: Ethyne (C2H2) - sp hybridization
 * 
 * Carbon forms 1 triple bond + 1 single bond (2 σ bonds, 2 π bonds)
 * Expected: SP hybridization
 */
void test_ethyne_sp(void) {
    const char* smiles = "C#C";
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Both carbons should be sp
    SmilesHybridization hyb0 = smiles_atom_hybridization(g, 0);
    SmilesHybridization hyb1 = smiles_atom_hybridization(g, 1);
    int passed = (hyb0 == SMILES_SP) && (hyb1 == SMILES_SP);
    
    print_test_result("Ethyne sp (C#C)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 4: Benzene (C6H6) - aromatic sp2 hybridization
 * 
 * Aromatic carbons in 6-membered ring with alternating bonds
 * Expected: AROMATIC hybridization (special case of sp2)
 */
void test_benzene_aromatic(void) {
    const char* smiles = "c1ccccc1";
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Need to detect rings and aromaticity first
    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);
    
    // All 6 carbons should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 6; i++) {
        SmilesHybridization hyb = smiles_atom_hybridization(g, i);
        if (hyb != SMILES_AROMATIC) {
            all_aromatic = 0;
            break;
        }
    }
    
    print_test_result("Benzene aromatic (c1ccccc1)", all_aromatic);
    smiles_graph_free(g);
}

/**
 * @brief Test 5: Pyridine (C5H5N) - aromatic nitrogen
 * 
 * Nitrogen in aromatic 6-membered ring
 * Expected: AROMATIC hybridization
 */
void test_pyridine_aromatic_nitrogen(void) {
    const char* smiles = "c1ccncc1";  // Pyridine
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);
    
    // Nitrogen at index 3 should be aromatic
    SmilesHybridization hyb = smiles_atom_hybridization(g, 3);
    int passed = (hyb == SMILES_AROMATIC);
    
    print_test_result("Pyridine aromatic N (c1ccncc1)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 6: Formaldehyde (CH2O) - sp2 carbonyl oxygen
 * 
 * Oxygen with double bond (C=O)
 * Expected: SP2 hybridization
 */
void test_carbonyl_sp2_oxygen(void) {
    const char* smiles = "C=O";  // Formaldehyde
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Oxygen at index 1 should be sp2
    SmilesHybridization hyb = smiles_atom_hybridization(g, 1);
    int passed = (hyb == SMILES_SP2);
    
    print_test_result("Carbonyl sp2 O (C=O)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 7: Acetonitrile (CH3CN) - sp nitrile carbon
 * 
 * Carbon with triple bond (C≡N)
 * Expected: SP hybridization
 */
void test_nitrile_sp_carbon(void) {
    const char* smiles = "CC#N";  // Acetonitrile
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Nitrile carbon at index 1 should be sp
    SmilesHybridization hyb = smiles_atom_hybridization(g, 1);
    int passed = (hyb == SMILES_SP);
    
    print_test_result("Nitrile sp C (CC#N)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 8: Ethanol (C2H5OH) - sp3 oxygen
 * 
 * Oxygen with two single bonds (C-O-H)
 * Expected: SP3 hybridization
 */
void test_ethanol_sp3_oxygen(void) {
    const char* smiles = "CCO";  // Ethanol
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Oxygen at index 2 should be sp3
    SmilesHybridization hyb = smiles_atom_hybridization(g, 2);
    int passed = (hyb == SMILES_SP3);
    
    print_test_result("Ethanol sp3 O (CCO)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 9: Formaldehyde - sp2 carbon
 * 
 * Carbon with double bond (C=O)
 * Expected: SP2 hybridization
 */
void test_formaldehyde_sp2_carbon(void) {
    const char* smiles = "C=O";  // Formaldehyde
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Carbon at index 0 should be sp2
    SmilesHybridization hyb = smiles_atom_hybridization(g, 0);
    int passed = (hyb == SMILES_SP2);
    
    print_test_result("Formaldehyde sp2 C (C=O)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Test 10: Propyne with substituent
 * 
 * Terminal and internal sp carbons
 * Expected: Both SP hybridization
 */
void test_acetylene_substituent(void) {
    const char* smiles = "CC#C";  // Propyne
    SmilesGraph* g = smiles_parse(smiles);
    assert(g != NULL);
    
    // Both triple-bonded carbons (index 1 and 2) should be sp
    SmilesHybridization hyb1 = smiles_atom_hybridization(g, 1);
    SmilesHybridization hyb2 = smiles_atom_hybridization(g, 2);
    int passed = (hyb1 == SMILES_SP) && (hyb2 == SMILES_SP);
    
    print_test_result("Propyne sp C (CC#C)", passed);
    smiles_graph_free(g);
}

/**
 * @brief Main test runner
 */
int main(void) {
    printf(COLOR_BLUE "=== Atomic Hybridization Tests ===" COLOR_RESET "\n\n");
    
    printf(COLOR_BLUE "--- Basic Tests ---" COLOR_RESET "\n");
    test_methane_sp3();
    test_ethene_sp2();
    test_ethyne_sp();
    test_benzene_aromatic();
    
    printf("\n" COLOR_BLUE "--- Advanced Tests ---" COLOR_RESET "\n");
    test_pyridine_aromatic_nitrogen();
    test_carbonyl_sp2_oxygen();
    test_nitrile_sp_carbon();
    test_ethanol_sp3_oxygen();
    test_formaldehyde_sp2_carbon();
    test_acetylene_substituent();
    
    printf("\n" COLOR_BLUE "=== Test Summary ===" COLOR_RESET "\n");
    printf("Passed: %d\n", tests_passed);
    printf("Failed: %d\n", tests_failed);
    printf("Total:  %d\n", tests_passed + tests_failed);
    
    return (tests_failed == 0) ? 0 : 1;
}
