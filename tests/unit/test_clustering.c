/**
 * @file test_clustering.c
 * @brief Test suite for clustering coefficient algorithms
 * 
 * Tests local clustering coefficient, global clustering, and transitivity
 * for molecular graph analysis.
 * 
 * Domain References:
 * - Watts & Strogatz (1998): "Collective dynamics of 'small-world' networks"
 * - Newman (2003): "The structure and function of complex networks"
 * - Saramäki et al. (2007): "Generalizations of the clustering coefficient"
 * 
 * Applications in Chemistry:
 * - Rigidity detection: High clustering → cyclic/rigid structures
 * - Bond order analysis: Triangle density correlates with π-system overlap
 * - Conformational stability: High clustering → limited rotational freedom
 * - Scaffold identification: Core structures have high clustering
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>

#define ASSERT_FLOAT_EQ(a, b, tolerance) \
    do { \
        float _a = (a); \
        float _b = (b); \
        float _tol = (tolerance); \
        if (fabsf(_a - _b) > _tol) { \
            fprintf(stderr, "[FAIL] %s:%d: Expected %.6f, got %.6f (tolerance %.6f)\n", \
                    __FILE__, __LINE__, _b, _a, _tol); \
            exit(1); \
        } \
    } while(0)

/**
 * Test 1: Linear chain (propane) - Zero clustering
 * 
 * Linear molecules have no triangles → C = 0 for all vertices
 * Propane: C-C-C (no closed triangles possible)
 */
void test_linear_chain_zero_clustering(void) {
    printf("Test 1: Linear chain (propane) - Zero clustering...\n");
    
    SmilesGraph* graph = smiles_parse("CCC");
    assert(graph != NULL && "Failed to parse propane");
    
    // Allocate arrays for local clustering coefficients
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    // Calculate local clustering coefficients
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // All vertices in linear chain should have C = 0
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    // Global clustering should be 0
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    // Transitivity should be 0 (no triangles)
    float transitivity = smiles_transitivity(graph);
    ASSERT_FLOAT_EQ(transitivity, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Linear chain has zero clustering\n");
}

/**
 * Test 2: Benzene ring - Ring clustering
 * 
 * Benzene: c1ccccc1 (regular hexagon)
 * Despite being a ring, benzene has C = 0 because:
 * - Each carbon has 2 neighbors (degree = 2)
 * - But those 2 neighbors are NOT connected to each other
 * - Example: Atom 0 → neighbors {1, 5}, but edge (1,5) doesn't exist
 * 
 * For clustering > 0, need smaller rings (triangles/squares) or fused rings
 */
void test_benzene_ring_clustering(void) {
    printf("Test 2: Benzene ring - Zero clustering (hexagon has no triangles)...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    assert(graph != NULL && "Failed to parse benzene");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // Hexagonal ring: each vertex's 2 neighbors are not connected
    // No triangles exist in a simple 6-membered ring
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    float transitivity = smiles_transitivity(graph);
    ASSERT_FLOAT_EQ(transitivity, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Benzene ring has zero clustering (hexagon = no triangles)\n");
}

/**
 * Test 3: Branched molecule (isobutane) - Mixed clustering
 * 
 * Isobutane: CC(C)C (central C connected to 3 terminal C)
 * Central C: degree 3, but no triangles (star graph)
 * Terminal C: degree 1, undefined clustering (needs >= 2 neighbors)
 */
void test_branched_molecule(void) {
    printf("Test 3: Branched molecule (isobutane) - Mixed clustering...\n");
    
    SmilesGraph* graph = smiles_parse("CC(C)C");
    assert(graph != NULL && "Failed to parse isobutane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // Terminal carbons (degree 1): clustering undefined → 0.0
    // Central carbon (degree 3): no triangles between branches → 0.0
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Branched molecule has zero clustering (no triangles)\n");
}

/**
 * Test 4: Cyclopropane - Maximum clustering
 * 
 * Cyclopropane: C1CC1 (3-membered ring)
 * Perfect triangle: all vertices form one complete triangle
 * C(v) = 2×1 / (2×1) = 1.0 for all vertices
 */
void test_cyclopropane_perfect_triangle(void) {
    printf("Test 4: Cyclopropane - Perfect triangle...\n");
    
    SmilesGraph* graph = smiles_parse("C1CC1");
    assert(graph != NULL && "Failed to parse cyclopropane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // All 3 vertices have degree 2, and both neighbors are connected
    // C(v) = 2×1 / (2×1) = 1.0
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 1.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 1.0f, 1e-6);
    
    // Transitivity: 3 triangles, 3 triads → T = 3×3 / 3 = 3.0 / 3 = 1.0
    float transitivity = smiles_transitivity(graph);
    ASSERT_FLOAT_EQ(transitivity, 1.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Cyclopropane has perfect clustering (C=1.0)\n");
}

/**
 * Test 5: Naphthalene - Fused rings with triangles
 * 
 * Naphthalene: c1ccc2ccccc2c1 (two fused benzene rings)
 * The fusion creates shared edges, but still no triangles in the structure
 * Naphthalene is a polycyclic aromatic with two hexagons
 * For high clustering, need structures where vertices form actual triangles
 */
void test_naphthalene_fused_rings(void) {
    printf("Test 5: Naphthalene - Fused rings...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccc2ccccc2c1");
    assert(graph != NULL && "Failed to parse naphthalene");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // Even fused hexagonal rings don't form triangles
    // The bridgehead atoms have degree 3, but their neighbors aren't all connected
    float max_clustering = 0.0f;
    for (int i = 0; i < graph->num_atoms; i++) {
        assert(local_clustering[i] >= 0.0f && local_clustering[i] <= 1.0f);
        if (local_clustering[i] > max_clustering) {
            max_clustering = local_clustering[i];
        }
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    assert(global >= 0.0f && global <= 1.0f);
    
    float transitivity = smiles_transitivity(graph);
    assert(transitivity >= 0.0f && transitivity <= 1.0f);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Naphthalene fused rings (max C = %.3f)\n", max_clustering);
}

/**
 * Test 6: Star graph (neopentane) - Central hub zero clustering
 * 
 * Neopentane: CC(C)(C)C (central C connected to 4 terminal C)
 * Central C: degree 4, but no triangles between branches
 * Classic "star graph" topology: C(center) = 0
 */
void test_star_graph_zero_clustering(void) {
    printf("Test 6: Star graph (neopentane) - Zero clustering...\n");
    
    SmilesGraph* graph = smiles_parse("CC(C)(C)C");
    assert(graph != NULL && "Failed to parse neopentane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // All vertices have C = 0 (star graph has no triangles)
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Star graph has zero clustering\n");
}

/**
 * Test 7: Toluene - Aromatic ring with substituent
 * 
 * Toluene: Cc1ccccc1 (benzene with CH3 substituent)
 * Ring: hexagonal (no triangles)
 * Methyl carbon: degree 1, undefined clustering
 */
void test_toluene_partial_clustering(void) {
    printf("Test 7: Toluene - Aromatic ring with substituent...\n");
    
    SmilesGraph* graph = smiles_parse("Cc1ccccc1");
    assert(graph != NULL && "Failed to parse toluene");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // All carbons should have C = 0.0 (hexagonal ring + no triangles)
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Toluene has zero clustering (hexagonal ring)\n");
}

/**
 * Test 8: Single atom (methane) - Undefined clustering
 * 
 * Single atom or atoms with degree < 2 have undefined clustering
 * Convention: return 0.0 for undefined cases
 */
void test_single_atom_undefined(void) {
    printf("Test 8: Single atom (methane) - Undefined clustering...\n");
    
    SmilesGraph* graph = smiles_parse("C");
    assert(graph != NULL && "Failed to parse methane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // Single atom: clustering undefined → 0.0
    ASSERT_FLOAT_EQ(local_clustering[0], 0.0f, 1e-6);
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Single atom has undefined clustering (returns 0.0)\n");
}

/**
 * Test 9: Cubane - 3D cage structure (no triangles)
 * 
 * Cubane: C12C3C4C1C5C4C3C25 (8-membered cube)
 * Despite being a cage, cubane has C = 0 because:
 * - Each vertex has degree 3
 * - But the 3 neighbors form square faces, not triangles
 * - Cube geometry: neighbors aren't pairwise connected
 */
void test_cubane_cage_structure(void) {
    printf("Test 9: Cubane - 3D cage (no triangles, square faces)...\n");
    
    SmilesGraph* graph = smiles_parse("C12C3C4C1C5C4C3C25");
    assert(graph != NULL && "Failed to parse cubane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // All vertices should have C = 0 (cube has square faces, not triangles)
    for (int i = 0; i < graph->num_atoms; i++) {
        ASSERT_FLOAT_EQ(local_clustering[i], 0.0f, 1e-6);
    }
    
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Cubane has zero clustering (square faces, not triangles)\n");
}

/**
 * Test 10: Compare global vs transitivity
 * 
 * Global clustering: Average of local clustering coefficients
 * Transitivity: Ratio of triangles to triads (weighted by degree)
 * 
 * For regular graphs (all same degree): Global ≈ Transitivity
 * For irregular graphs: Can differ significantly
 */
void test_global_vs_transitivity(void) {
    printf("Test 10: Compare global clustering vs transitivity...\n");
    
    // Test on cyclopropane (has triangles)
    SmilesGraph* cyclopropane = smiles_parse("C1CC1");
    assert(cyclopropane != NULL);
    
    float global_cyclopropane = smiles_global_clustering_coefficient(cyclopropane);
    float transitivity_cyclopropane = smiles_transitivity(cyclopropane);
    
    // For perfect triangle, both should be 1.0
    ASSERT_FLOAT_EQ(global_cyclopropane, 1.0f, 1e-6);
    ASSERT_FLOAT_EQ(transitivity_cyclopropane, 1.0f, 1e-6);
    
    smiles_graph_free(cyclopropane);
    
    // Test on star graph (highly irregular, no triangles)
    SmilesGraph* star = smiles_parse("CC(C)(C)C");
    assert(star != NULL);
    
    float global_star = smiles_global_clustering_coefficient(star);
    float transitivity_star = smiles_transitivity(star);
    
    // Both should be 0 for star graph (no triangles)
    ASSERT_FLOAT_EQ(global_star, 0.0f, 1e-6);
    ASSERT_FLOAT_EQ(transitivity_star, 0.0f, 1e-6);
    
    smiles_graph_free(star);
    
    printf("  ✓ Global clustering and transitivity behave correctly\n");
}

/**
 * Test 11: Adamantane - Diamond cage (no triangles)
 * 
 * Adamantane: C1C2CC3CC1CC(C2)C3 (diamond-like cage)
 * Despite being rigid, adamantane has C = 0 because:
 * - Structure contains 6-membered rings (cyclohexane chairs)
 * - No triangular faces in the diamond lattice
 * - Very rigid, but rigidity doesn't imply high clustering
 */
void test_adamantane_cage(void) {
    printf("Test 11: Adamantane - Diamond cage (no triangles)...\n");
    
    SmilesGraph* graph = smiles_parse("C1C2CC3CC1CC(C2)C3");
    assert(graph != NULL && "Failed to parse adamantane");
    
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    assert(local_clustering != NULL);
    
    bool success = smiles_local_clustering_coefficient(graph, local_clustering);
    assert(success && "Failed to calculate local clustering");
    
    // Adamantane has 6-membered rings, no triangles
    float global = smiles_global_clustering_coefficient(graph);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    float transitivity = smiles_transitivity(graph);
    ASSERT_FLOAT_EQ(transitivity, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Adamantane has zero clustering (6-membered rings)\n");
}

/**
 * Test 12: Null input validation
 * 
 * Test error handling for null inputs
 */
void test_null_input_validation(void) {
    printf("Test 12: Null input validation...\n");
    
    SmilesGraph* graph = smiles_parse("CCC");
    assert(graph != NULL);
    
    // Test null graph
    float* local_clustering = calloc(graph->num_atoms, sizeof(float));
    bool success = smiles_local_clustering_coefficient(NULL, local_clustering);
    assert(!success && "Should fail on null graph");
    
    // Test null output array
    success = smiles_local_clustering_coefficient(graph, NULL);
    assert(!success && "Should fail on null output array");
    
    // Test null for global clustering
    float global = smiles_global_clustering_coefficient(NULL);
    ASSERT_FLOAT_EQ(global, 0.0f, 1e-6);
    
    // Test null for transitivity
    float transitivity = smiles_transitivity(NULL);
    ASSERT_FLOAT_EQ(transitivity, 0.0f, 1e-6);
    
    free(local_clustering);
    smiles_graph_free(graph);
    printf("  ✓ Null input validation works correctly\n");
}

int main(void) {
    printf("=== Clustering Coefficient Test Suite ===\n");
    printf("Testing local clustering, global clustering, and transitivity\n\n");
    
    test_linear_chain_zero_clustering();
    test_benzene_ring_clustering();
    test_branched_molecule();
    test_cyclopropane_perfect_triangle();
    test_naphthalene_fused_rings();
    test_star_graph_zero_clustering();
    test_toluene_partial_clustering();
    test_single_atom_undefined();
    test_cubane_cage_structure();
    test_global_vs_transitivity();
    test_adamantane_cage();
    test_null_input_validation();
    
    printf("\n=== All Clustering Coefficient Tests Passed ===\n");
    printf("✓ 12/12 tests passing\n");
    printf("✓ Local clustering coefficient\n");
    printf("✓ Global clustering coefficient\n");
    printf("✓ Transitivity\n");
    printf("✓ Null input validation\n");
    
    return 0;
}
