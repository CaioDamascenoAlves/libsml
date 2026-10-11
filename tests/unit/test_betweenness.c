/**
 * @file test_betweenness.c
 * @brief Test suite for Betweenness Centrality implementation
 *
 * Methodology: Test-Driven Development (TDD)
 * Algorithm: Brandes' algorithm (2001) - O(V·E) for unweighted graphs
 *
 * Domain: Betweenness centrality measures how often an atom lies on
 * shortest paths between other atoms. High betweenness indicates:
 * - "Bridge atoms" connecting functional groups
 * - Linkers in drug scaffolds
 * - Critical atoms for molecular flexibility
 * - Targets for scaffold hopping in drug design
 *
 * Test cases cover:
 * - Symmetric molecules (benzene - uniform BC)
 * - Linear chains (center has highest BC)
 * - Branched molecules (branch point has high BC)
 * - Drug molecules (aspirin - identify linkers)
 * - Bridge structures (biphenyl - bridge atom)
 *
 * References:
 * - Brandes (2001) - "A faster algorithm for betweenness centrality"
 * - Freeman (1977) - Original betweenness definition
 * - Batista (2008) - Molecular applications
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

void test_benzene_uniform(void) {
    // Benzene: c1ccccc1
    // All atoms symmetric - equal betweenness
    SmilesGraph* g = smiles_parse("c1ccccc1");

    if (!g) {
        print_result("Benzene uniform betweenness", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // All atoms should have same betweenness
    int passed = success;
    if (success) {
        float first = bc[0];
        for (int i = 1; i < g->num_atoms && passed; i++) {
            if (fabsf(bc[i] - first) > EPSILON) {
                passed = 0;
            }
        }
    }

    print_result("Benzene uniform betweenness", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_linear_chain(void) {
    // Linear chain: CCCCC
    // Center atom should have highest betweenness
    SmilesGraph* g = smiles_parse("CCCCC");

    if (!g) {
        print_result("Linear chain (center highest)", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // bc[2] (middle) should be highest
    // bc[0], bc[4] (ends) should be 0
    int passed = success && 
                 bc[2] > bc[1] && 
                 bc[1] > bc[0] &&
                 fabsf(bc[0]) < EPSILON &&
                 fabsf(bc[4]) < EPSILON;

    print_result("Linear chain (center highest)", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_branched_molecule(void) {
    // Isobutane: CC(C)C
    // Branch point (atom 1) should have highest betweenness
    SmilesGraph* g = smiles_parse("CC(C)C");

    if (!g) {
        print_result("Branched molecule (branch point)", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // bc[1] (branch point) should be highest
    int passed = success && bc[1] > bc[0] && bc[1] > bc[2] && bc[1] > bc[3];

    print_result("Branched molecule (branch point)", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_aspirin_linker(void) {
    // Aspirin: CC(=O)Oc1ccccc1C(=O)O
    // Ester oxygen (linker) should have high betweenness
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

    if (!g) {
        print_result("Aspirin linker identification", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // Find atom with highest betweenness
    int max_idx = 0;
    float max_bc = bc[0];
    for (int i = 1; i < g->num_atoms; i++) {
        if (bc[i] > max_bc) {
            max_bc = bc[i];
            max_idx = i;
        }
    }

    // Ester oxygen (atom 3) should be linker
    // Or nearby atoms (C=O group: 1, 2, 3)
    int passed = success && (max_idx >= 1 && max_idx <= 4);

    print_result("Aspirin linker identification", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_biphenyl_bridge(void) {
    // Biphenyl: c1ccccc1c2ccccc2
    // Bridge carbons connecting rings have high betweenness
    SmilesGraph* g = smiles_parse("c1ccccc1c2ccccc2");

    if (!g) {
        print_result("Biphenyl bridge atoms", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // Find two atoms with highest betweenness (bridge atoms)
    float max1 = 0, max2 = 0;
    for (int i = 0; i < g->num_atoms; i++) {
        if (bc[i] > max1) {
            max2 = max1;
            max1 = bc[i];
        } else if (bc[i] > max2) {
            max2 = bc[i];
        }
    }

    // Bridge atoms should have significantly higher BC than ring atoms
    int passed = success && max1 > 10.0f;  // Arbitrary threshold

    print_result("Biphenyl bridge atoms", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_single_atom(void) {
    // Single atom: C
    // Betweenness = 0 (no paths)
    SmilesGraph* g = smiles_parse("C");

    if (!g) {
        print_result("Single atom (BC=0)", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    int passed = success && fabsf(bc[0]) < EPSILON;

    print_result("Single atom (BC=0)", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_cyclopropane(void) {
    // Cyclopropane: C1CC1
    // All atoms equivalent in cycle
    SmilesGraph* g = smiles_parse("C1CC1");

    if (!g) {
        print_result("Cyclopropane (symmetric)", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // All should have same betweenness (cycle symmetry)
    int passed = success;
    if (success) {
        float first = bc[0];
        for (int i = 1; i < g->num_atoms && passed; i++) {
            if (fabsf(bc[i] - first) > EPSILON) {
                passed = 0;
            }
        }
    }

    print_result("Cyclopropane (symmetric)", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_identify_linkers(void) {
    // Aspirin: CC(=O)Oc1ccccc1C(=O)O
    // Should identify ester linker
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

    if (!g) {
        print_result("Identify linkers API", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    smiles_betweenness_centrality(g, bc);

    int linkers[10];
    int n_linkers = smiles_identify_linkers(g, bc, linkers, 10, 1.2f);

    // Should find at least 1 linker
    int passed = (n_linkers >= 1 && n_linkers <= 5);

    print_result("Identify linkers API", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_star_graph(void) {
    // Star graph: CC(C)(C)C
    // Central carbon has highest betweenness
    SmilesGraph* g = smiles_parse("CC(C)(C)C");

    if (!g) {
        print_result("Star graph (center highest)", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // bc[1] (center) should be highest
    // All leaf atoms should have BC = 0
    int passed = success && bc[1] > 5.0f &&
                 fabsf(bc[0]) < EPSILON &&
                 fabsf(bc[2]) < EPSILON &&
                 fabsf(bc[3]) < EPSILON &&
                 fabsf(bc[4]) < EPSILON;

    print_result("Star graph (center highest)", passed);

    free(bc);
    smiles_graph_free(g);
}

void test_naphthalene(void) {
    // Naphthalene: c1ccc2ccccc2c1
    // Bridge atoms between rings have higher BC
    SmilesGraph* g = smiles_parse("c1ccc2ccccc2c1");

    if (!g) {
        print_result("Naphthalene fused rings", 0);
        return;
    }

    float* bc = (float*)calloc(g->num_atoms, sizeof(float));
    int success = smiles_betweenness_centrality(g, bc);

    // Should compute successfully for fused system
    int passed = success;

    print_result("Naphthalene fused rings", passed);

    free(bc);
    smiles_graph_free(g);
}

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           BETWEENNESS CENTRALITY TEST SUITE               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    printf("--- Symmetric Molecules ---\n");
    test_benzene_uniform();
    test_cyclopropane();

    printf("\n--- Linear and Branched Structures ---\n");
    test_linear_chain();
    test_branched_molecule();
    test_star_graph();

    printf("\n--- Drug Molecules and Linkers ---\n");
    test_aspirin_linker();
    test_biphenyl_bridge();
    test_identify_linkers();

    printf("\n--- Edge Cases ---\n");
    test_single_atom();
    test_naphthalene();

    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           All Betweenness tests completed!               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    return failures == 0 ? 0 : 1;
}
