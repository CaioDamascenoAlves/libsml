/**
 * @file test_pagerank.c
 * @brief Test suite for Molecular PageRank implementation
 *
 * Methodology: Test-Driven Development (TDD)
 * Algorithm: PageRank adapted for molecular graphs
 *
 * Domain: Molecular PageRank predicts:
 * - Aromatic reactivity sites (electrophilic substitution)
 * - Electron density distribution
 * - NMR chemical shift patterns
 * - Charge delocalization in conjugated systems
 *
 * Test cases cover:
 * - Symmetric molecules (benzene - uniform PR expected)
 * - Asymmetric molecules (toluene - substituent effects)
 * - Fused aromatic systems (naphthalene)
 * - Heterocycles (pyridine - electronegative effects)
 * - Non-aromatic molecules (edge cases)
 *
 * References:
 * - Page & Brin (1998) - Original PageRank algorithm
 * - Estrada (2010) - Centrality in molecular networks
 * - Balaban (1985) - Topological indices
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_RESET   "\033[0m"

#define EPSILON 0.01f  /* Tolerance for float comparison */

static int failures = 0;

void print_result(const char* test_name, int passed) {
    if (!passed) failures++;
    printf("  %s[%s]%s %s\n",
           passed ? COLOR_GREEN : COLOR_RED,
           passed ? "OK" : "FAIL",
           COLOR_RESET, test_name);
}

/* Helper: Check if all values in array are approximately equal */
int all_approximately_equal(const float* arr, int size, float expected, float tolerance) {
    for (int i = 0; i < size; i++) {
        if (fabsf(arr[i] - expected) > tolerance) {
            return 0;
        }
    }
    return 1;
}

/* Helper: Find index of maximum value */
int argmax(const float* arr, int size) {
    int max_idx = 0;
    float max_val = arr[0];
    for (int i = 1; i < size; i++) {
        if (arr[i] > max_val) {
            max_val = arr[i];
            max_idx = i;
        }
    }
    return max_idx;
}

// ============================================================================
// TEST CASES: Symmetric Molecules
// ============================================================================

void test_benzene_uniform_pagerank(void) {
    // Benzene: c1ccccc1 (6 carbons, symmetric)
    // Expected: All PageRank values ≈ 1/6 = 0.1667
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("Benzene PageRank (uniform distribution)", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // Check that all values are approximately 1/6
    float expected = 1.0f / 6.0f;
    int all_equal = all_approximately_equal(pr, 6, expected, EPSILON);

    int passed = (success && all_equal);
    print_result("Benzene PageRank (uniform distribution)", passed);

    if (!passed && success) {
        printf("    Expected: %.4f for all atoms\n", expected);
        printf("    Got: ");
        for (int i = 0; i < 6; i++) {
            printf("%.4f ", pr[i]);
        }
        printf("\n");
    }

    free(pr);
    smiles_graph_free(g);
}

void test_cyclopentane_uniform(void) {
    // Cyclopentane: C1CCCC1 (5 carbons, symmetric, non-aromatic)
    // Expected: All PageRank values ≈ 1/5 = 0.20
    SmilesGraph* g = smiles_parse("C1CCCC1");

    if (!g) {
        print_result("Cyclopentane PageRank (uniform)", 0);
        return;
    }

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    float expected = 1.0f / 5.0f;
    int all_equal = all_approximately_equal(pr, 5, expected, EPSILON);

    int passed = (success && all_equal);
    print_result("Cyclopentane PageRank (uniform)", passed);

    free(pr);
    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Asymmetric Molecules
// ============================================================================

void test_toluene_substituent_effect(void) {
    // Toluene: Cc1ccccc1 (methyl group breaks symmetry)
    // Expected: Methyl carbon has lower PageRank than ring carbons
    SmilesGraph* g = smiles_parse("Cc1ccccc1");

    if (!g) {
        print_result("Toluene PageRank (substituent effect)", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // Atom 0 is methyl (degree=1), should have lower PR than ring atoms
    // Ring atoms should have similar but not identical PR
    int methyl_lower = (pr[0] < pr[1]) && (pr[0] < pr[2]);

    int passed = (success && methyl_lower);
    print_result("Toluene PageRank (substituent effect)", passed);

    if (!passed && success) {
        printf("    Methyl PR: %.4f, Ring PR: %.4f, %.4f\n", pr[0], pr[1], pr[2]);
    }

    free(pr);
    smiles_graph_free(g);
}

void test_pyridine_heteroatom_effect(void) {
    // Pyridine: n1ccccc1 (nitrogen is more electronegative)
    // Expected: Nitrogen may have different PR than carbons
    SmilesGraph* g = smiles_parse("n1ccccc1");

    if (!g) {
        print_result("Pyridine PageRank (heteroatom effect)", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // All values should be ≈ 1/6 (topological symmetry)
    // Note: PageRank is purely topological, doesn't account for electronegativity
    float expected = 1.0f / 6.0f;
    int all_similar = all_approximately_equal(pr, 6, expected, EPSILON);

    int passed = (success && all_similar);
    print_result("Pyridine PageRank (topological symmetry)", passed);

    free(pr);
    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Fused Aromatic Systems
// ============================================================================

void test_naphthalene_fused_rings(void) {
    // Naphthalene: c1ccc2ccccc2c1 (two fused benzene rings)
    // Expected: Fusion atoms (atoms 3 and 8) have higher degree → different PR
    SmilesGraph* g = smiles_parse("c1ccc2ccccc2c1");

    if (!g) {
        print_result("Naphthalene PageRank (fused system)", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // Fusion atoms should have higher PR (degree 3 vs degree 2)
    // Find atoms with degree 3
    int has_variation = 0;
    float min_pr = pr[0], max_pr = pr[0];
    for (int i = 1; i < 10; i++) {
        if (pr[i] < min_pr) min_pr = pr[i];
        if (pr[i] > max_pr) max_pr = pr[i];
    }
    has_variation = (max_pr - min_pr > EPSILON);

    int passed = (success && has_variation);
    print_result("Naphthalene PageRank (fused system)", passed);

    if (!passed && success) {
        printf("    PR range: [%.4f, %.4f]\n", min_pr, max_pr);
    }

    free(pr);
    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Reactive Site Prediction
// ============================================================================

void test_predict_reactive_site_benzene(void) {
    // Benzene: All sites equally reactive (symmetric)
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("Benzene reactive site prediction", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    int site = smiles_predict_reactive_site(g, pr);

    // Should return a valid site (any carbon)
    int passed = (site >= 0 && site < 6);
    print_result("Benzene reactive site prediction", passed);

    free(pr);
    smiles_graph_free(g);
}

void test_predict_reactive_site_toluene(void) {
    // Toluene: Ring should be predicted, not methyl
    SmilesGraph* g = smiles_parse("Cc1ccccc1");

    if (!g) {
        print_result("Toluene reactive site prediction", 0);
        return;
    }

    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    int site = smiles_predict_reactive_site(g, pr);

    // Site should NOT be 0 (methyl), should be ring carbon
    int passed = (site > 0 && site <= 6);
    print_result("Toluene reactive site prediction (not methyl)", passed);

    if (!passed) {
        printf("    Predicted site: %d (expected: 1-6, got: %d)\n", site, site);
    }

    free(pr);
    smiles_graph_free(g);
}

// ============================================================================
// TEST CASES: Edge Cases
// ============================================================================

void test_linear_chain(void) {
    // Propane: CCC (no rings, linear chain)
    // Expected: Middle carbon has higher PR (higher degree)
    SmilesGraph* g = smiles_parse("CCC");

    if (!g) {
        print_result("Linear chain PageRank", 0);
        return;
    }

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // Middle atom (index 1) should have highest PR
    int middle_highest = (pr[1] > pr[0]) && (pr[1] > pr[2]);

    int passed = (success && middle_highest);
    print_result("Linear chain PageRank (center higher)", passed);

    if (!passed && success) {
        printf("    PR: %.4f, %.4f, %.4f\n", pr[0], pr[1], pr[2]);
    }

    free(pr);
    smiles_graph_free(g);
}

void test_single_atom(void) {
    // Methane: C (single atom)
    // Expected: PR = 1.0
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Single atom PageRank", 0);
        return;
    }

    float* pr = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_molecular_pagerank(g, pr, 0.85f, 100, 1e-6f);

    // Single atom should have PR = 1.0
    int passed = (success && fabsf(pr[0] - 1.0f) < EPSILON);
    print_result("Single atom PageRank (PR=1.0)", passed);

    free(pr);
    smiles_graph_free(g);
}

void test_convergence_parameters(void) {
    // Test with different damping factors and iterations
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("PageRank convergence parameters", 0);
        return;
    }

    float* pr1 = (float*)calloc(g->num_atoms, sizeof(float));
    float* pr2 = (float*)calloc(g->num_atoms, sizeof(float));

    // Test 1: Low iterations should still converge for benzene
    int success1 = smiles_molecular_pagerank(g, pr1, 0.85f, 10, 1e-6f);

    // Test 2: High damping
    int success2 = smiles_molecular_pagerank(g, pr2, 0.95f, 100, 1e-6f);

    // Both should succeed and produce reasonable values
    int passed = (success1 && success2 && pr1[0] > 0.1f && pr2[0] > 0.1f);
    print_result("PageRank convergence parameters", passed);

    free(pr1);
    free(pr2);
    smiles_graph_free(g);
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           MOLECULAR PAGERANK TEST SUITE                   ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    printf("%s--- Symmetric Molecules ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_benzene_uniform_pagerank();
    test_cyclopentane_uniform();

    printf("\n%s--- Asymmetric Molecules ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_toluene_substituent_effect();
    test_pyridine_heteroatom_effect();

    printf("\n%s--- Fused Aromatic Systems ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_naphthalene_fused_rings();

    printf("\n%s--- Reactive Site Prediction ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_predict_reactive_site_benzene();
    test_predict_reactive_site_toluene();

    printf("\n%s--- Edge Cases ---%s\n", COLOR_YELLOW, COLOR_RESET);
    test_linear_chain();
    test_single_atom();
    test_convergence_parameters();

    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           All PageRank tests completed!                   ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    return failures == 0 ? 0 : 1;
}
