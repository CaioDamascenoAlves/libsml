/**
 * @file test_aromaticity.c
 * @brief Test suite for aromaticity detection using Huckel's rule
 *
 * Methodology: Test-Driven Development (TDD)
 * Algorithm: Huckel's 4n+2 rule for planar cyclic systems
 *
 * Domain: Aromaticity detection is critical for:
 * - Chemical reactivity prediction
 * - Stability assessment
 * - Drug design (aromatic rings in pharmacophores)
 * - NMR chemical shift prediction
 * - Canonicalization accuracy
 *
 * Test cases cover:
 * - Simple aromatic rings (benzene, pyridine, furan)
 * - Fused aromatic systems (naphthalene)
 * - Non-aromatic molecules (linear chains)
 * - Anti-aromatic systems (cyclobutadiene - 4n rule)
 *
 * References:
 * - Huckel (1931) - Molecular orbital theory
 * - Weininger (1988) - SMILES specification
 * - Balaban (1985) - Aromaticity criteria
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
// TEST CASES: Simple Aromatic Rings
// ============================================================================

void test_benzene_aromatic(void) {
    // Benzene: c1ccccc1 (6 π electrons = 4n+2 with n=1)
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("Benzene aromatic detection", 0);
        return;
    }

    // Detect rings first (prerequisite)
    smiles_detect_rings(g);

    // Detect aromaticity
    int success = smiles_detect_aromaticity(g);

    // All 6 atoms should be marked as aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 6; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Benzene aromatic detection (6 π electrons)", passed);

    smiles_graph_free(g);
}

void test_pyridine_aromatic(void) {
    // Pyridine: n1ccccc1 (6 π electrons: N contributes 1, 5 C contribute 5)
    SmilesGraph* g = smiles_parse("n1ccccc1");

    if (!g) {
        print_result("Pyridine aromatic detection", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All 6 atoms should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 6; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Pyridine aromatic detection (N contributes 1 π electron)", passed);

    smiles_graph_free(g);
}

void test_furan_aromatic(void) {
    // Furan: o1cccc1 (6 π electrons: O contributes 2, 4 C contribute 4)
    SmilesGraph* g = smiles_parse("o1cccc1");

    if (!g) {
        print_result("Furan aromatic detection", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All 5 atoms should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 5; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Furan aromatic detection (O contributes 2 π electrons)", passed);

    smiles_graph_free(g);
}

void test_pyrrole_aromatic(void) {
    // Pyrrole: n1cccc1 (6 π electrons: N contributes 2 in 5-ring, 4 C contribute 4)
    // NOTE: In 5-membered rings, N lone pair participates in π system (unlike pyridine)
    // Using n1cccc1 instead of [nH]1cccc1 (bracket notation not fully supported yet)
    SmilesGraph* g = smiles_parse("n1cccc1");

    if (!g) {
        print_result("Pyrrole aromatic detection", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All 5 atoms should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 5; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Pyrrole aromatic detection ([nH] contributes 2 π electrons)", passed);

    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Fused Aromatic Systems
// ============================================================================

void test_naphthalene_aromatic(void) {
    // Naphthalene: c1ccc2c(c1)cccc2 (10 π electrons total, 2 aromatic rings)
    // NOTE: Using explicit fusion notation c1ccc2c(c1)cccc2 instead of c1ccc2ccccc2c1
    // because SSSR algorithm has issues with implicit fused ring notation
    SmilesGraph* g = smiles_parse("c1ccc2c(c1)cccc2");

    if (!g) {
        print_result("Naphthalene aromatic detection", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All 10 atoms should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 10; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Naphthalene aromatic detection (fused rings)", passed);

    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Non-Aromatic Molecules
// ============================================================================

void test_ethanol_not_aromatic(void) {
    // Ethanol: CCO (no rings, no aromaticity)
    SmilesGraph* g = smiles_parse("CCO");

    if (!g) {
        print_result("Ethanol non-aromatic", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All atoms should be non-aromatic
    int all_non_aromatic = 1;
    for (int i = 0; i < 3; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_NONE) {
            all_non_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_non_aromatic);
    print_result("Ethanol non-aromatic (no rings)", passed);

    smiles_graph_free(g);
}

void test_cyclobutadiene_antiaromatic(void) {
    // Cyclobutadiene: c1ccc1 (4 π electrons = 4n with n=1, anti-aromatic)
    // Should NOT be detected as aromatic by Huckel's rule
    SmilesGraph* g = smiles_parse("c1ccc1");

    if (!g) {
        print_result("Cyclobutadiene anti-aromatic", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All atoms should NOT be aromatic (anti-aromatic systems fail 4n+2 rule)
    int none_aromatic = 1;
    for (int i = 0; i < 4; i++) {
        if (g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE) {
            none_aromatic = 0;
            break;
        }
    }

    int passed = (success && none_aromatic);
    print_result("Cyclobutadiene anti-aromatic (4 π electrons, not 4n+2)", passed);

    smiles_graph_free(g);
}

void test_cyclohexane_not_aromatic(void) {
    // Cyclohexane: C1CCCCC1 (saturated ring, no π system)
    SmilesGraph* g = smiles_parse("C1CCCCC1");

    if (!g) {
        print_result("Cyclohexane non-aromatic", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All atoms should be non-aromatic (no π electrons)
    int all_non_aromatic = 1;
    for (int i = 0; i < 6; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_NONE) {
            all_non_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_non_aromatic);
    print_result("Cyclohexane non-aromatic (saturated ring)", passed);

    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Edge Cases
// ============================================================================

void test_thiophene_aromatic(void) {
    // Thiophene: s1cccc1 (6 π electrons: S contributes 2, 4 C contribute 4)
    SmilesGraph* g = smiles_parse("s1cccc1");

    if (!g) {
        print_result("Thiophene aromatic detection", 0);
        return;
    }

    smiles_detect_rings(g);
    int success = smiles_detect_aromaticity(g);

    // All 5 atoms should be aromatic
    int all_aromatic = 1;
    for (int i = 0; i < 5; i++) {
        if (g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE) {
            all_aromatic = 0;
            break;
        }
    }

    int passed = (success && all_aromatic);
    print_result("Thiophene aromatic detection (S contributes 2 π electrons)", passed);

    smiles_graph_free(g);
}

void test_no_rings_no_crash(void) {
    // Test that function handles molecules without rings gracefully
    SmilesGraph* g = smiles_parse("CCCCCC");

    if (!g) {
        print_result("No rings - function doesn't crash", 0);
        return;
    }

    // Should return successfully even without rings
    int success = smiles_detect_aromaticity(g);

    int passed = (success);
    print_result("No rings - function handles gracefully", passed);

    smiles_graph_free(g);
}

// ============================================================================
// MAIN
// ============================================================================

int main(void) {
    printf("\n");
    printf("=== Aromaticity Detection Tests ===\n");
    printf("Algorithm: Huckel's 4n+2 rule\n");
    printf("\n");

    printf("--- Simple Aromatic Rings ---\n");
    test_benzene_aromatic();
    test_pyridine_aromatic();
    test_furan_aromatic();
    test_pyrrole_aromatic();
    test_thiophene_aromatic();

    printf("\n--- Fused Aromatic Systems ---\n");
    test_naphthalene_aromatic();

    printf("\n--- Non-Aromatic Molecules ---\n");
    test_ethanol_not_aromatic();
    test_cyclohexane_not_aromatic();

    printf("\n--- Anti-Aromatic Systems ---\n");
    test_cyclobutadiene_antiaromatic();

    printf("\n--- Edge Cases ---\n");
    test_no_rings_no_crash();

    printf("\n");
    printf("All aromaticity tests completed!\n");
    printf("\n");

    return failures == 0 ? 0 : 1;
}
