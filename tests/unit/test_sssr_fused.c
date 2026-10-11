/**
 * @file test_sssr_fused.c
 * @brief Test suite for SSSR algorithm on fused ring systems
 * 
 * RATIONALE: Current SSSR implementation has a bug with fused aromatic systems.
 * This test file documents the expected behavior and will guide the refactoring.
 * 
 * Status: EXPECTED TO FAIL initially (documenting the bug)
 * Goal: All tests passing after SSSR refactoring
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_RESET   "\033[0m"

int tests_run = 0;
int tests_passed = 0;

void print_result(const char* test_name, int passed) {
    tests_run++;
    if (passed) tests_passed++;
    
    printf("  %s[%s]%s %s\n",
           passed ? COLOR_GREEN : COLOR_RED,
           passed ? "OK" : "FAIL",
           COLOR_RESET, test_name);
}

/**
 * @brief Helper: Check if ring contains specific atoms (order-independent)
 */
bool ring_contains_atoms(int* ring, int ring_size, int* expected, int expected_size) {
    if (ring_size != expected_size) return false;
    
    // Sort both arrays for comparison
    int* ring_sorted = (int*)malloc(ring_size * sizeof(int));
    int* exp_sorted = (int*)malloc(expected_size * sizeof(int));
    
    memcpy(ring_sorted, ring, ring_size * sizeof(int));
    memcpy(exp_sorted, expected, expected_size * sizeof(int));
    
    // Bubble sort (simple, small arrays)
    for (int i = 0; i < ring_size - 1; i++) {
        for (int j = 0; j < ring_size - i - 1; j++) {
            if (ring_sorted[j] > ring_sorted[j+1]) {
                int temp = ring_sorted[j];
                ring_sorted[j] = ring_sorted[j+1];
                ring_sorted[j+1] = temp;
            }
        }
    }
    for (int i = 0; i < expected_size - 1; i++) {
        for (int j = 0; j < expected_size - i - 1; j++) {
            if (exp_sorted[j] > exp_sorted[j+1]) {
                int temp = exp_sorted[j];
                exp_sorted[j] = exp_sorted[j+1];
                exp_sorted[j+1] = temp;
            }
        }
    }
    
    bool match = (memcmp(ring_sorted, exp_sorted, ring_size * sizeof(int)) == 0);
    
    free(ring_sorted);
    free(exp_sorted);
    return match;
}

/**
 * @brief Helper: Check if two rings are identical (order-independent)
 */
bool rings_are_identical(int* ring1, int size1, int* ring2, int size2) {
    return ring_contains_atoms(ring1, size1, ring2, size2);
}

/**
 * @brief Helper: Check if all rings in a set are distinct
 */
bool all_rings_distinct(SmilesGraph* g) {
    for (int i = 0; i < g->ring_count; i++) {
        for (int j = i + 1; j < g->ring_count; j++) {
            if (rings_are_identical(g->ring_atoms[i], g->ring_sizes[i],
                                   g->ring_atoms[j], g->ring_sizes[j])) {
                printf("      DUPLICATE: Ring %d and Ring %d are identical\n", i, j);
                return false;
            }
        }
    }
    return true;
}

// ============================================================================
// TEST CASES: Fused Ring Systems
// ============================================================================

void test_naphthalene_two_distinct_rings(void) {
    // Naphthalene: c1ccc2ccccc2c1
    // Structure: Two fused benzene rings sharing atoms 3 and 8
    //
    //    0---1---2
    //    |       |
    //    9   3---8
    //    |   |
    //    4---5---6---7
    //
    // Expected rings:
    //   Ring 0: [0, 1, 2, 3, 8, 9] (left ring)
    //   Ring 1: [3, 4, 5, 6, 7, 8] (right ring)
    
    SmilesGraph* g = smiles_parse("c1ccc2ccccc2c1");
    
    if (!g) {
        print_result("Naphthalene: Parse SMILES", 0);
        return;
    }
    
    smiles_detect_rings(g);
    
    // Test 1: Should find exactly 2 rings
    int passed_count = (g->ring_count == 2);
    print_result("Naphthalene: Detect 2 rings", passed_count);
    
    if (g->ring_count != 2) {
        printf("      Expected: 2 rings, Got: %d rings\n", g->ring_count);
        smiles_graph_free(g);
        return;
    }
    
    // Test 2: All rings should be distinct (no duplicates)
    int passed_distinct = all_rings_distinct(g);
    print_result("Naphthalene: Rings are distinct", passed_distinct);
    
    // Test 3: Both rings should be size 6
    int passed_size = (g->ring_sizes[0] == 6 && g->ring_sizes[1] == 6);
    print_result("Naphthalene: Both rings size 6", passed_size);
    
    // Test 4: All 10 atoms should be covered
    bool* covered = (bool*)calloc(g->num_atoms, sizeof(bool));
    for (int i = 0; i < g->ring_count; i++) {
        for (int j = 0; j < g->ring_sizes[i]; j++) {
            covered[g->ring_atoms[i][j]] = true;
        }
    }
    int atoms_covered = 0;
    for (int i = 0; i < g->num_atoms; i++) {
        if (covered[i]) atoms_covered++;
    }
    free(covered);
    
    int passed_coverage = (atoms_covered == 10);
    print_result("Naphthalene: All 10 atoms in rings", passed_coverage);
    
    if (!passed_coverage) {
        printf("      Expected: 10 atoms covered, Got: %d atoms covered\n", atoms_covered);
    }
    
    smiles_graph_free(g);
}

void test_anthracene_three_distinct_rings(void) {
    // Anthracene: c1ccc2cc3ccccc3cc2c1
    // Structure: Three fused benzene rings (linear)
    // Expected: 3 rings, all size 6, all 14 atoms covered
    
    SmilesGraph* g = smiles_parse("c1ccc2cc3ccccc3cc2c1");
    
    if (!g) {
        print_result("Anthracene: Parse SMILES", 0);
        return;
    }
    
    smiles_detect_rings(g);
    
    // Test 1: Should find exactly 3 rings
    int passed_count = (g->ring_count == 3);
    print_result("Anthracene: Detect 3 rings", passed_count);
    
    if (g->ring_count != 3) {
        printf("      Expected: 3 rings, Got: %d rings\n", g->ring_count);
        smiles_graph_free(g);
        return;
    }
    
    // Test 2: All rings distinct
    int passed_distinct = all_rings_distinct(g);
    print_result("Anthracene: Rings are distinct", passed_distinct);
    
    // Test 3: All rings size 6
    int all_size_6 = 1;
    for (int i = 0; i < 3; i++) {
        if (g->ring_sizes[i] != 6) all_size_6 = 0;
    }
    print_result("Anthracene: All rings size 6", all_size_6);
    
    // Test 4: All 14 atoms covered
    bool* covered = (bool*)calloc(g->num_atoms, sizeof(bool));
    for (int i = 0; i < g->ring_count; i++) {
        for (int j = 0; j < g->ring_sizes[i]; j++) {
            covered[g->ring_atoms[i][j]] = true;
        }
    }
    int atoms_covered = 0;
    for (int i = 0; i < g->num_atoms; i++) {
        if (covered[i]) atoms_covered++;
    }
    free(covered);
    
    int passed_coverage = (atoms_covered == 14);
    print_result("Anthracene: All 14 atoms in rings", passed_coverage);
    
    smiles_graph_free(g);
}

void test_biphenyl_two_separate_rings(void) {
    // Biphenyl: c1ccccc1c2ccccc2
    // Structure: Two benzene rings connected by single bond (NOT fused)
    // Expected: 2 rings, both size 6, NO shared atoms
    
    SmilesGraph* g = smiles_parse("c1ccccc1c2ccccc2");
    
    if (!g) {
        print_result("Biphenyl: Parse SMILES", 0);
        return;
    }
    
    smiles_detect_rings(g);
    
    // Test 1: Should find exactly 2 rings
    int passed_count = (g->ring_count == 2);
    print_result("Biphenyl: Detect 2 rings", passed_count);
    
    if (g->ring_count != 2) {
        smiles_graph_free(g);
        return;
    }
    
    // Test 2: Rings should NOT share atoms
    bool has_overlap = false;
    for (int i = 0; i < g->ring_sizes[0] && !has_overlap; i++) {
        int atom1 = g->ring_atoms[0][i];
        for (int j = 0; j < g->ring_sizes[1]; j++) {
            if (atom1 == g->ring_atoms[1][j]) {
                has_overlap = true;
                break;
            }
        }
    }
    
    print_result("Biphenyl: Rings do NOT overlap", !has_overlap);
    
    smiles_graph_free(g);
}

void test_simple_rings_still_work(void) {
    // Regression test: Ensure simple rings still work after refactoring
    
    // Benzene
    SmilesGraph* g1 = smiles_parse("c1ccccc1");
    smiles_detect_rings(g1);
    int benzene_ok = (g1 && g1->ring_count == 1 && g1->ring_sizes[0] == 6);
    print_result("Benzene: 1 ring size 6 (regression)", benzene_ok);
    smiles_graph_free(g1);
    
    // Cyclohexane
    SmilesGraph* g2 = smiles_parse("C1CCCCC1");
    smiles_detect_rings(g2);
    int cyclohexane_ok = (g2 && g2->ring_count == 1 && g2->ring_sizes[0] == 6);
    print_result("Cyclohexane: 1 ring size 6 (regression)", cyclohexane_ok);
    smiles_graph_free(g2);
    
    // Furan (5-membered)
    SmilesGraph* g3 = smiles_parse("o1cccc1");
    smiles_detect_rings(g3);
    int furan_ok = (g3 && g3->ring_count == 1 && g3->ring_sizes[0] == 5);
    print_result("Furan: 1 ring size 5 (regression)", furan_ok);
    smiles_graph_free(g3);
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  SSSR Algorithm Tests - Fused Ring Systems                ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    printf("%s--- Fused Ring Systems (PRIMARY BUGS) ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_naphthalene_two_distinct_rings();
    test_anthracene_three_distinct_rings();
    
    printf("\n%s--- Bridged Ring Systems (SHOULD WORK) ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_biphenyl_two_separate_rings();
    
    printf("\n%s--- Regression Tests (MUST NOT BREAK) ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_simple_rings_still_work();
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  Summary: %d/%d tests passed                               ║\n", tests_passed, tests_run);
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    if (tests_passed == tests_run) {
        printf("%s✅ ALL TESTS PASSED! SSSR refactoring successful!%s\n\n", COLOR_GREEN, COLOR_RESET);
        return 0;
    } else {
        printf("%s❌ %d/%d tests FAILED. Continue refactoring SSSR algorithm.%s\n\n", 
               COLOR_RED, tests_run - tests_passed, tests_run, COLOR_RESET);
        return 1;
    }
}
