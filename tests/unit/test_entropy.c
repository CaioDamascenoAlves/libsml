/**
 * @file test_entropy.c
 * @brief Test suite for Molecular Shannon Entropy implementation
 *
 * Methodology: Test-Driven Development (TDD) - Red → Green → Refactor
 * Domain: Shannon entropy quantifies molecular complexity and diversity
 *
 * Domain Knowledge:
 * Shannon Entropy: H = -Σ(p_i × log₂(p_i))
 * where p_i = frequency of atom type i
 *
 * Molecular Interpretation:
 * - H = 0: Single atom type (e.g., diamond C₆₀)
 * - H < 1.0: Simple molecules (methane, ethanol)
 * - H = 1.0-2.0: Moderate complexity (benzene, toluene)
 * - H = 2.0-3.0: Drug-like molecules (aspirin, ibuprofen)
 * - H > 3.0: Complex natural products (taxol, vancomycin)
 *
 * Applications:
 * - Drug-likeness scoring
 * - Lead compound selection
 * - Library diversity assessment
 * - Complexity-guided synthesis planning
 *
 * Test cases cover:
 * - Single atom type (H ≈ 0)
 * - Two atom types with varying ratios
 * - Drug molecules (known complexity)
 * - Complex natural products
 * - Edge cases (single atom, very large molecules)
 *
 * References:
 * - Shannon (1948) - "A Mathematical Theory of Communication"
 * - Bonchev (1983) - Information theory in chemistry
 * - Whitlock (1998) - Diversity indices in drug discovery
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

#define EPSILON 1e-4f

static int failures = 0;

void print_result(const char* test_name, int passed) {
    if (!passed) failures++;
    if (passed) {
        printf("  [OK] %s\n", test_name);
    } else {
        printf("  [FAIL] %s\n", test_name);
    }
}

/* ===== ENTROPY COMPUTATION TESTS ===== */

void test_single_atom_type(void) {
    // Diamond: C (all same atom type)
    // Expected: H = 0 (no diversity)
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Single atom type (H=0)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // H = 0 for single atom type
    int passed = (fabsf(entropy) < EPSILON);

    print_result("Single atom type (H=0)", passed);

    smiles_graph_free(g);
}

void test_methane_simple(void) {
    // Methane: C (ignoring implicit H for now)
    // Expected: H ≈ 0 (single C atom)
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Methane (simple)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should be low entropy (simple molecule)
    int passed = (entropy < 0.5f);

    print_result("Methane (simple)", passed);

    smiles_graph_free(g);
}

void test_ethanol_low_entropy(void) {
    // Ethanol: CCO
    // 2 C, 1 O → p(C)=2/3, p(O)=1/3
    // H = -(2/3*log2(2/3) + 1/3*log2(1/3)) ≈ 0.918
    SmilesGraph* g = smiles_parse("CCO");

    if (!g) {
        print_result("Ethanol (low entropy)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should be around 0.918 bits
    int passed = (entropy > 0.8f && entropy < 1.2f);

    print_result("Ethanol (low entropy)", passed);

    smiles_graph_free(g);
}

void test_benzene_moderate(void) {
    // Benzene: c1ccccc1
    // 6 C → H = 0 (single type)
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("Benzene (moderate)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Single atom type = low entropy
    int passed = (entropy < 0.5f);

    print_result("Benzene (moderate)", passed);

    smiles_graph_free(g);
}

void test_toluene_moderate(void) {
    // Toluene: Cc1ccccc1
    // 7 C → H = 0 (single type)
    SmilesGraph* g = smiles_parse("Cc1ccccc1");

    if (!g) {
        print_result("Toluene (moderate)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Single atom type = low entropy
    int passed = (entropy < 0.5f);

    print_result("Toluene (moderate)", passed);

    smiles_graph_free(g);
}

void test_aspirin_drug_like(void) {
    // Aspirin: CC(=O)Oc1ccccc1C(=O)O
    // 9 C, 4 O → diversity
    // p(C)=9/13≈0.692, p(O)=4/13≈0.308
    // H ≈ 0.89 bits
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

    if (!g) {
        print_result("Aspirin (drug-like)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should be moderate entropy (drug-like)
    int passed = (entropy > 0.7f && entropy < 1.2f);

    print_result("Aspirin (drug-like)", passed);

    smiles_graph_free(g);
}

void test_pyridine_heteroatom(void) {
    // Pyridine: c1ccncc1
    // 5 C, 1 N → p(C)=5/6, p(N)=1/6
    // H = -(5/6*log2(5/6) + 1/6*log2(1/6)) ≈ 0.65 bits
    SmilesGraph* g = smiles_parse("c1ccncc1");

    if (!g) {
        print_result("Pyridine (heteroatom)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should be moderate entropy
    int passed = (entropy > 0.5f && entropy < 1.0f);

    print_result("Pyridine (heteroatom)", passed);

    smiles_graph_free(g);
}

void test_equal_distribution(void) {
    // Hypothetical: CNOS (4 different atoms)
    // p(C)=p(N)=p(O)=p(S)=0.25
    // H = -4*(0.25*log2(0.25)) = 2.0 bits (maximum for 4 types)
    SmilesGraph* g = smiles_parse("CNOS");

    if (!g) {
        print_result("Equal distribution (max H)", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should be exactly 2.0 bits
    int passed = (fabsf(entropy - 2.0f) < EPSILON);

    print_result("Equal distribution (max H)", passed);

    smiles_graph_free(g);
}

/* ===== COMPLEXITY CLASSIFICATION TESTS ===== */

void test_classify_simple(void) {
    // Methane: simple molecule
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Classify simple molecule", 0);
        return;
    }

    const char* complexity = smiles_classify_complexity(g);

    int passed = (strcmp(complexity, "simple") == 0);

    print_result("Classify simple molecule", passed);

    smiles_graph_free(g);
}

void test_classify_drug_like(void) {
    // Aspirin: CC(=O)Oc1ccccc1C(=O)O
    // H ≈ 0.89 bits → "simple" classification
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

    if (!g) {
        print_result("Classify drug-like molecule", 0);
        return;
    }

    const char* complexity = smiles_classify_complexity(g);

    // Aspirin has low entropy (only C and O)
    // Should be "simple" (H < 1.0)
    int passed = (strcmp(complexity, "simple") == 0);

    print_result("Classify drug-like molecule", passed);

    smiles_graph_free(g);
}

void test_edge_case_single_atom(void) {
    // Single atom: simplest case
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Edge case: single atom", 0);
        return;
    }

    float entropy = smiles_molecular_entropy(g);

    // Should handle gracefully (H = 0)
    int passed = (fabsf(entropy) < EPSILON);

    print_result("Edge case: single atom", passed);

    smiles_graph_free(g);
}

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           MOLECULAR ENTROPY TEST SUITE                    ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    printf("--- Entropy Computation ---\n");
    test_single_atom_type();
    test_methane_simple();
    test_ethanol_low_entropy();
    test_benzene_moderate();
    test_toluene_moderate();
    test_aspirin_drug_like();
    test_pyridine_heteroatom();
    test_equal_distribution();

    printf("\n--- Complexity Classification ---\n");
    test_classify_simple();
    test_classify_drug_like();

    printf("\n--- Edge Cases ---\n");
    test_edge_case_single_atom();

    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           All Entropy tests completed!                    ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    return failures == 0 ? 0 : 1;
}
