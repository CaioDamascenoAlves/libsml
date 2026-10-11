/*
 * test_degree_closeness.c - Test suite for Degree and Closeness Centrality
 * 
 * Domain Knowledge:
 * ==================
 * 
 * DEGREE CENTRALITY
 * -----------------
 * Definition: Number of edges connected to a vertex (node degree)
 * Normalized: degree / (n-1) where n = number of vertices
 * 
 * Applications in Drug Design:
 * - Hub Detection: Identify highly connected atoms (binding hotspots)
 * - Drug Target Identification: Central atoms in protein-ligand interactions
 * - Binding Site Prediction: High-degree atoms often participate in binding
 * - Scaffold Analysis: Core atoms with many connections
 * 
 * Chemistry Interpretation:
 * - High degree = atom with many bonds (e.g., quaternary carbon, phosphate)
 * - Correlates with synthetic accessibility (branching points)
 * - Important for fragment-based drug design (attachment points)
 * 
 * CLOSENESS CENTRALITY
 * --------------------
 * Definition: Inverse of average shortest path distance to all other vertices
 * Formula: C(v) = (n-1) / Σ d(v,u) where d = shortest path distance
 * 
 * Applications in Drug Design:
 * - Central Atom Identification: Atoms equidistant from all others
 * - Metabolic Stability: Central atoms protected from metabolism
 * - Core-Periphery Detection: Distinguish scaffold from substituents
 * - Drug-Like Properties: Central atoms correlate with better ADME
 * 
 * Chemistry Interpretation:
 * - High closeness = atom in "center" of molecule
 * - Low closeness = peripheral atoms (substituents, terminal groups)
 * - Correlates with 3D shape (globular vs elongated molecules)
 * 
 * References:
 * -----------
 * - Freeman, L. C. (1978) "Centrality in social networks conceptual clarification"
 * - Sabidussi, G. (1966) "The centrality index of a graph"
 * - Batista, J. et al. (2008) "A study of molecular topology centrality measures"
 * - Estrada, E. (2006) "Characterization of 3D molecular structure"
 * 
 * Complexity:
 * -----------
 * - Degree Centrality: O(V) - trivial, just count edges
 * - Closeness Centrality: O(V²) with BFS from each vertex
 *                         O(V³) with Floyd-Warshall all-pairs shortest paths
 * 
 * Test Strategy:
 * --------------
 * 1. Simple molecules with known degree/closeness patterns
 * 2. Symmetric molecules (all atoms equal centrality)
 * 3. Hub molecules (star graph, quaternary carbons)
 * 4. Linear vs branched (different closeness profiles)
 * 5. Drug molecules (realistic complexity)
 * 6. Edge cases (single atom, disconnected)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

/* Test result formatting */
static int failures = 0;

static void print_result(const char* test_name, int passed) {
    if (!passed) failures++;
    if (passed) {
        printf("  [OK] %s\n", test_name);
    } else {
        printf("  [FAIL] %s\n", test_name);
    }
}

/* ===== DEGREE CENTRALITY TESTS ===== */

void test_degree_simple_chain(void) {
    // Propane: C-C-C
    // Degrees: [1, 2, 1] (terminal carbons degree 1, center degree 2)
    SmilesGraph* graph = smiles_parse("CCC");
    
    if (!graph) {
        print_result("Degree: Simple chain", 0);
        return;
    }
    
    float* degree = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_degree_centrality(graph, degree);
    
    int passed = success &&
                 fabs(degree[0] - 1.0f) < 0.01f &&  // Terminal C
                 fabs(degree[1] - 2.0f) < 0.01f &&  // Center C
                 fabs(degree[2] - 1.0f) < 0.01f;    // Terminal C
    
    print_result("Degree: Simple chain", passed);
    
    free(degree);
    smiles_graph_free(graph);
}

void test_degree_branched(void) {
    // Isobutane: C(C)(C)C - quaternary carbon hub
    // Center carbon has degree 4 (connected to 4 other carbons)
    SmilesGraph* graph = smiles_parse("CC(C)C");
    
    if (!graph) {
        print_result("Degree: Branched (quaternary)", 0);
        return;
    }
    
    float* degree = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_degree_centrality(graph, degree);
    
    // Find atom with max degree (should be 3, quaternary carbon)
    int max_idx = 0;
    for (int i = 1; i < graph->num_atoms; i++) {
        if (degree[i] > degree[max_idx]) {
            max_idx = i;
        }
    }
    
    int passed = success && fabs(degree[max_idx] - 3.0f) < 0.01f;
    
    print_result("Degree: Branched (quaternary)", passed);
    
    free(degree);
    smiles_graph_free(graph);
}

void test_degree_benzene_uniform(void) {
    // Benzene: all carbons have degree 2 (symmetric)
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    
    if (!graph) {
        print_result("Degree: Benzene uniform", 0);
        return;
    }
    
    float* degree = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_degree_centrality(graph, degree);
    
    // All atoms should have degree 2
    int passed = success;
    for (int i = 0; i < graph->num_atoms && passed; i++) {
        if (fabs(degree[i] - 2.0f) > 0.01f) {
            passed = 0;
        }
    }
    
    print_result("Degree: Benzene uniform", passed);
    
    free(degree);
    smiles_graph_free(graph);
}

void test_degree_normalized(void) {
    // Propane normalized: degree / (n-1) = degree / 2
    // Degrees: [1, 2, 1] → Normalized: [0.5, 1.0, 0.5]
    SmilesGraph* graph = smiles_parse("CCC");
    
    if (!graph) {
        print_result("Degree: Normalized", 0);
        return;
    }
    
    float* norm_degree = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_normalized_degree_centrality(graph, norm_degree);
    
    int passed = success &&
                 fabs(norm_degree[0] - 0.5f) < 0.01f &&
                 fabs(norm_degree[1] - 1.0f) < 0.01f &&
                 fabs(norm_degree[2] - 0.5f) < 0.01f;
    
    print_result("Degree: Normalized", passed);
    
    free(norm_degree);
    smiles_graph_free(graph);
}

void test_degree_single_atom(void) {
    // Single atom: degree = 0
    SmilesGraph* graph = smiles_parse("C");
    
    if (!graph) {
        print_result("Degree: Single atom", 0);
        return;
    }
    
    float* degree = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_degree_centrality(graph, degree);
    
    int passed = success && fabs(degree[0] - 0.0f) < 0.01f;
    
    print_result("Degree: Single atom", passed);
    
    free(degree);
    smiles_graph_free(graph);
}

/* ===== CLOSENESS CENTRALITY TESTS ===== */

void test_closeness_linear_chain(void) {
    // Pentane: C-C-C-C-C
    // Center atom (index 2) should have highest closeness
    // Distances from center: [2,1,0,1,2] → sum = 6 → closeness = 4/6 = 0.667
    SmilesGraph* graph = smiles_parse("CCCCC");
    
    if (!graph) {
        print_result("Closeness: Linear chain", 0);
        return;
    }
    
    float* closeness = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_closeness_centrality(graph, closeness);
    
    // Find atom with max closeness (should be center, index 2)
    int max_idx = 0;
    for (int i = 1; i < graph->num_atoms; i++) {
        if (closeness[i] > closeness[max_idx]) {
            max_idx = i;
        }
    }
    
    int passed = success && (max_idx == 2);
    
    print_result("Closeness: Linear chain", passed);
    
    free(closeness);
    smiles_graph_free(graph);
}

void test_closeness_branched(void) {
    // Isobutane: branching point has highest closeness
    // Center is equidistant to all branches
    SmilesGraph* graph = smiles_parse("CC(C)C");
    
    if (!graph) {
        print_result("Closeness: Branched", 0);
        return;
    }
    
    float* closeness = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_closeness_centrality(graph, closeness);
    
    // Find atom with max closeness (should be branching point)
    int max_idx = 0;
    for (int i = 1; i < graph->num_atoms; i++) {
        if (closeness[i] > closeness[max_idx]) {
            max_idx = i;
        }
    }
    
    // Max closeness should be > 0.9 (very central)
    int passed = success && closeness[max_idx] > 0.9f;
    
    print_result("Closeness: Branched", passed);
    
    free(closeness);
    smiles_graph_free(graph);
}

void test_closeness_benzene_uniform(void) {
    // Benzene: all atoms equidistant (symmetric) → all have same closeness
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    
    if (!graph) {
        print_result("Closeness: Benzene uniform", 0);
        return;
    }
    
    float* closeness = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_closeness_centrality(graph, closeness);
    
    // All atoms should have same closeness (tolerance 0.01)
    int passed = success;
    for (int i = 1; i < graph->num_atoms && passed; i++) {
        if (fabs(closeness[i] - closeness[0]) > 0.01f) {
            passed = 0;
        }
    }
    
    print_result("Closeness: Benzene uniform", passed);
    
    free(closeness);
    smiles_graph_free(graph);
}

void test_closeness_single_atom(void) {
    // Single atom: closeness = 0 (undefined, no other atoms)
    SmilesGraph* graph = smiles_parse("C");
    
    if (!graph) {
        print_result("Closeness: Single atom", 0);
        return;
    }
    
    float* closeness = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_closeness_centrality(graph, closeness);
    
    // For single atom, closeness should be 0.0 (special case)
    int passed = success && fabs(closeness[0] - 0.0f) < 0.01f;
    
    print_result("Closeness: Single atom", passed);
    
    free(closeness);
    smiles_graph_free(graph);
}

void test_closeness_star_graph(void) {
    // Neopentane: C(C)(C)(C)C - star graph with center hub
    // Center has closeness = 1.0 (distance 1 to all others)
    // Periphery has closeness = 0.57 (distance 2 to most atoms)
    SmilesGraph* graph = smiles_parse("CC(C)(C)C");
    
    if (!graph) {
        print_result("Closeness: Star graph (neopentane)", 0);
        return;
    }
    
    float* closeness = (float*)malloc(graph->num_atoms * sizeof(float));
    int success = smiles_closeness_centrality(graph, closeness);
    
    // Find max closeness (center hub)
    int max_idx = 0;
    for (int i = 1; i < graph->num_atoms; i++) {
        if (closeness[i] > closeness[max_idx]) {
            max_idx = i;
        }
    }
    
    // Center should have very high closeness (> 0.95)
    int passed = success && closeness[max_idx] > 0.95f;
    
    print_result("Closeness: Star graph (neopentane)", passed);
    
    free(closeness);
    smiles_graph_free(graph);
}

/* ===== COMBINED TESTS ===== */

void test_degree_vs_closeness(void) {
    // In star graph: center has both high degree AND high closeness
    // In linear chain: center has low degree but high closeness
    // This test verifies they measure different things
    
    SmilesGraph* star = smiles_parse("CC(C)(C)C");
    SmilesGraph* chain = smiles_parse("CCCCC");
    
    if (!star || !chain) {
        print_result("Degree vs Closeness correlation", 0);
        if (star) smiles_graph_free(star);
        if (chain) smiles_graph_free(chain);
        return;
    }
    
    float* star_degree = (float*)malloc(star->num_atoms * sizeof(float));
    float* star_closeness = (float*)malloc(star->num_atoms * sizeof(float));
    float* chain_degree = (float*)malloc(chain->num_atoms * sizeof(float));
    float* chain_closeness = (float*)malloc(chain->num_atoms * sizeof(float));
    
    smiles_degree_centrality(star, star_degree);
    smiles_closeness_centrality(star, star_closeness);
    smiles_degree_centrality(chain, chain_degree);
    smiles_closeness_centrality(chain, chain_closeness);
    
    // Star: find center (max degree and max closeness should be same atom)
    int star_max_deg = 0, star_max_close = 0;
    for (int i = 1; i < star->num_atoms; i++) {
        if (star_degree[i] > star_degree[star_max_deg]) star_max_deg = i;
        if (star_closeness[i] > star_closeness[star_max_close]) star_max_close = i;
    }
    
    // Chain: center has high closeness but low degree
    int chain_max_close = 0;
    for (int i = 1; i < chain->num_atoms; i++) {
        if (chain_closeness[i] > chain_closeness[chain_max_close]) chain_max_close = i;
    }
    
    int passed = (star_max_deg == star_max_close) &&  // Star: both metrics agree
                 (chain_degree[chain_max_close] < 3.0f);  // Chain center has degree 2
    
    print_result("Degree vs Closeness correlation", passed);
    
    free(star_degree);
    free(star_closeness);
    free(chain_degree);
    free(chain_closeness);
    smiles_graph_free(star);
    smiles_graph_free(chain);
}

/* ===== MAIN TEST RUNNER ===== */

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║      DEGREE & CLOSENESS CENTRALITY TEST SUITE            ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    printf("--- Degree Centrality Tests ---\n");
    test_degree_simple_chain();
    test_degree_branched();
    test_degree_benzene_uniform();
    test_degree_normalized();
    test_degree_single_atom();
    
    printf("\n--- Closeness Centrality Tests ---\n");
    test_closeness_linear_chain();
    test_closeness_branched();
    test_closeness_benzene_uniform();
    test_closeness_single_atom();
    test_closeness_star_graph();
    
    printf("\n--- Combined Analysis ---\n");
    test_degree_vs_closeness();
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║      All Degree/Closeness tests completed!               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    return failures == 0 ? 0 : 1;
}
