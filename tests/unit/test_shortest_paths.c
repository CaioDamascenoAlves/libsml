/**
 * @file test_shortest_paths.c
 * @brief Test suite for shortest path algorithms in molecular graphs
 * 
 * Tests BFS-based shortest paths for molecular distance calculations.
 * 
 * Domain References:
 * - Dijkstra (1959): "A note on two problems in connexion with graphs"
 * - Floyd (1962): "Algorithm 97: Shortest path"
 * - Cormen et al. (2009): "Introduction to Algorithms" (Ch. 24-25)
 * 
 * Applications in Chemistry:
 * - Bond distance: Shortest path = number of bonds between atoms
 * - Molecular diameter: Longest shortest path in molecule
 * - Fragment linking: Distance between functional groups
 * - Binding site proximity: Distance from active site to other regions
 * - Molecular shape: Eccentricity and radius characterization
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/**
 * Test 1: Linear chain distances
 * Pentane: C-C-C-C-C
 * Distance from atom 0: [0, 1, 2, 3, 4]
 */
void test_linear_chain_distances(void) {
    printf("Test 1: Linear chain (pentane) distances...\n");
    
    SmilesGraph* graph = smiles_parse("CCCCC");
    assert(graph != NULL);
    
    int* distances = calloc(graph->num_atoms, sizeof(int));
    int result = smiles_shortest_path_bfs(graph, 0, distances);
    assert(result == 0);
    
    // Expected distances from atom 0
    int expected[] = {0, 1, 2, 3, 4};
    for (int i = 0; i < graph->num_atoms; i++) {
        assert(distances[i] == expected[i]);
    }
    
    free(distances);
    smiles_graph_free(graph);
    printf("  ✓ Linear chain distances correct\n");
}

/**
 * Test 2: Benzene ring - Circular distances
 * Benzene: c1ccccc1
 * Max distance = 3 (diameter of hexagon)
 */
void test_benzene_ring_distances(void) {
    printf("Test 2: Benzene ring distances...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    assert(graph != NULL);
    
    int diameter = smiles_molecular_diameter(graph);
    assert(diameter == 3);  // Hexagon diameter = 3
    
    printf("  Benzene diameter = %d bonds\n", diameter);
    
    smiles_graph_free(graph);
    printf("  ✓ Benzene diameter correct\n");
}

/**
 * Test 3: Star graph - Hub at center
 * Neopentane: CC(C)(C)C
 * Central C is 1 bond away from all others
 */
void test_star_graph_distances(void) {
    printf("Test 3: Star graph (neopentane) distances...\n");
    
    SmilesGraph* graph = smiles_parse("CC(C)(C)C");
    assert(graph != NULL);
    
    // Central carbon (index 1) should have eccentricity = 1
    int eccentricity = smiles_eccentricity(graph, 1);
    assert(eccentricity == 1);
    
    // Diameter should be 2 (periphery to periphery through center)
    int diameter = smiles_molecular_diameter(graph);
    assert(diameter == 2);
    
    printf("  Neopentane: diameter = %d, center eccentricity = %d\n", diameter, eccentricity);
    
    smiles_graph_free(graph);
    printf("  ✓ Star graph distances correct\n");
}

/**
 * Test 4: Naphthalene - Fused rings
 * Naphthalene: c1ccc2ccccc2c1
 * Diameter > benzene due to elongated structure
 */
void test_naphthalene_distances(void) {
    printf("Test 4: Naphthalene fused rings distances...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccc2ccccc2c1");
    assert(graph != NULL);
    
    int diameter = smiles_molecular_diameter(graph);
    assert(diameter >= 4 && diameter <= 6);  // Elongated bicyclic system
    
    printf("  Naphthalene diameter = %d bonds\n", diameter);
    
    smiles_graph_free(graph);
    printf("  ✓ Naphthalene diameter reasonable\n");
}

/**
 * Test 5: All-pairs distances
 * Test distance matrix for small molecule
 */
void test_all_pairs_distances(void) {
    printf("Test 5: All-pairs distances matrix...\n");
    
    SmilesGraph* graph = smiles_parse("CCC");  // Propane
    assert(graph != NULL);
    
    int* distances = calloc(graph->num_atoms * graph->num_atoms, sizeof(int));
    int result = smiles_all_pairs_distances(graph, distances);
    assert(result == 0);
    
    // Check symmetry: d(i,j) = d(j,i)
    for (int i = 0; i < graph->num_atoms; i++) {
        for (int j = 0; j < graph->num_atoms; j++) {
            int d_ij = distances[i * graph->num_atoms + j];
            int d_ji = distances[j * graph->num_atoms + i];
            assert(d_ij == d_ji);
        }
    }
    
    // Check diagonal: d(i,i) = 0
    for (int i = 0; i < graph->num_atoms; i++) {
        assert(distances[i * graph->num_atoms + i] == 0);
    }
    
    free(distances);
    smiles_graph_free(graph);
    printf("  ✓ All-pairs distance matrix correct\n");
}

/**
 * Test 6: Molecular radius
 * Radius = min eccentricity (central atoms)
 */
void test_molecular_radius(void) {
    printf("Test 6: Molecular radius...\n");
    
    SmilesGraph* graph = smiles_parse("CCCCC");  // Pentane
    assert(graph != NULL);
    
    int radius = smiles_molecular_radius(graph);
    assert(radius == 2);  // Central atom (index 2) has eccentricity 2
    
    printf("  Pentane radius = %d bonds\n", radius);
    
    smiles_graph_free(graph);
    printf("  ✓ Molecular radius correct\n");
}

/**
 * Test 7: Single atom - Trivial distances
 */
void test_single_atom_distances(void) {
    printf("Test 7: Single atom distances...\n");
    
    SmilesGraph* graph = smiles_parse("C");
    assert(graph != NULL);
    
    int diameter = smiles_molecular_diameter(graph);
    assert(diameter == 0);
    
    int radius = smiles_molecular_radius(graph);
    assert(radius == 0);
    
    int eccentricity = smiles_eccentricity(graph, 0);
    assert(eccentricity == 0);
    
    smiles_graph_free(graph);
    printf("  ✓ Single atom trivial distances\n");
}

/**
 * Test 8: Null input validation
 */
void test_null_input_validation(void) {
    printf("Test 8: Null input validation...\n");
    
    SmilesGraph* graph = smiles_parse("CCC");
    assert(graph != NULL);
    
    int* distances = calloc(graph->num_atoms, sizeof(int));
    
    // Null graph
    int result = smiles_shortest_path_bfs(NULL, 0, distances);
    assert(result == -1);
    
    // Null distances
    result = smiles_shortest_path_bfs(graph, 0, NULL);
    assert(result == -1);
    
    // Invalid source
    result = smiles_shortest_path_bfs(graph, 999, distances);
    assert(result == -1);
    
    // Null for diameter
    int diameter = smiles_molecular_diameter(NULL);
    assert(diameter == -1);
    
    // Null for radius
    int radius = smiles_molecular_radius(NULL);
    assert(radius == -1);
    
    free(distances);
    smiles_graph_free(graph);
    printf("  ✓ Null input validation works correctly\n");
}

int main(void) {
    printf("=== Shortest Paths Test Suite ===\n");
    printf("Testing BFS-based shortest paths for molecular distances\n\n");
    
    test_linear_chain_distances();
    test_benzene_ring_distances();
    test_star_graph_distances();
    test_naphthalene_distances();
    test_all_pairs_distances();
    test_molecular_radius();
    test_single_atom_distances();
    test_null_input_validation();
    
    printf("\n=== All Shortest Paths Tests Passed ===\n");
    printf("✓ 8/8 tests passing\n");
    printf("✓ BFS shortest paths\n");
    printf("✓ All-pairs distances\n");
    printf("✓ Molecular diameter & radius\n");
    printf("✓ Eccentricity calculation\n");
    printf("✓ Null input validation\n");
    
    return 0;
}
