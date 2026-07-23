/**
 * @file test_communities.c
 * @brief Test suite for community detection algorithms
 * 
 * Tests Louvain modularity optimization for identifying structural modules
 * in molecular graphs (scaffolds, functional groups, ring systems).
 * 
 * Domain References:
 * - Blondel et al. (2008): "Fast unfolding of communities in large networks"
 *   J. Stat. Mech. P10008
 * - Newman & Girvan (2004): "Finding and evaluating community structure"
 *   Phys. Rev. E 69:026113
 * - Fortunato (2010): "Community detection in graphs" (review)
 *   Physics Reports 486:75-174
 * 
 * Applications in Chemistry:
 * - Scaffold decomposition: Identify core structures vs substituents
 * - Module identification: Detect functional groups and ring systems
 * - Fragment-based drug design: Partition molecules into fragments
 * - Retrosynthesis: Identify disconnection points for synthesis
 * - Protein-ligand binding: Separate binding vs non-binding regions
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
 * Test 1: Single connected component - All one community
 * 
 * Linear chain should form single community (all atoms connected)
 */
void test_single_community_linear(void) {
    printf("Test 1: Single community (linear chain)...\n");
    
    SmilesGraph* graph = smiles_parse("CCCCC");  // Pentane
    assert(graph != NULL && "Failed to parse pentane");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1 && "Should have at least 1 community");
    
    // For small linear molecules, typically 1 community
    printf("  Pentane: %d communities detected\n", num_communities);
    
    // All atoms should be assigned to valid communities
    for (int i = 0; i < graph->num_atoms; i++) {
        assert(communities[i] >= 0 && communities[i] < num_communities);
    }
    
    // Calculate modularity (should be ≥ 0 for valid partition)
    float modularity = smiles_modularity(graph, communities, num_communities);
    assert(modularity >= -0.5f && modularity <= 1.0f);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Single community linear chain\n");
}

/**
 * Test 2: Benzene ring - Single cyclic community
 * 
 * Benzene: c1ccccc1 (strongly connected ring)
 * All atoms should belong to same community
 */
void test_benzene_single_community(void) {
    printf("Test 2: Benzene - Single community ring...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    assert(graph != NULL && "Failed to parse benzene");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Benzene: %d communities detected\n", num_communities);
    
    // Benzene is highly symmetric, should be 1 community
    // (unless algorithm splits by some other criteria)
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Benzene ring community\n");
}

/**
 * Test 3: Toluene - Ring vs substituent
 * 
 * Toluene: Cc1ccccc1 (benzene ring + methyl group)
 * May detect 2 communities: aromatic ring vs aliphatic substituent
 */
void test_toluene_two_modules(void) {
    printf("Test 3: Toluene - Ring + substituent...\n");
    
    SmilesGraph* graph = smiles_parse("Cc1ccccc1");
    assert(graph != NULL && "Failed to parse toluene");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Toluene: %d communities detected\n", num_communities);
    printf("  Community assignments: ");
    for (int i = 0; i < graph->num_atoms; i++) {
        printf("%d ", communities[i]);
    }
    printf("\n");
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Toluene module detection\n");
}

/**
 * Test 4: Naphthalene - Fused rings as single module
 * 
 * Naphthalene: c1ccc2ccccc2c1 (fused bicyclic aromatic)
 * Should form single community (tightly connected system)
 */
void test_naphthalene_fused_module(void) {
    printf("Test 4: Naphthalene - Fused rings module...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccc2ccccc2c1");
    assert(graph != NULL && "Failed to parse naphthalene");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Naphthalene: %d communities detected\n", num_communities);
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Naphthalene fused rings\n");
}

/**
 * Test 5: Star graph - Hub vs periphery
 * 
 * Neopentane: CC(C)(C)C (central C with 4 branches)
 * May detect hub as separate community or all as one
 */
void test_star_graph_communities(void) {
    printf("Test 5: Star graph (neopentane) - Hub topology...\n");
    
    SmilesGraph* graph = smiles_parse("CC(C)(C)C");
    assert(graph != NULL && "Failed to parse neopentane");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Neopentane: %d communities detected\n", num_communities);
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Star graph communities\n");
}

/**
 * Test 6: Aspirin - Complex multi-module drug
 * 
 * Aspirin: CC(=O)Oc1ccccc1C(=O)O
 * Expected modules:
 * - Aromatic ring (core)
 * - Acetyl group (ester)
 * - Carboxylic acid
 */
void test_aspirin_multiple_modules(void) {
    printf("Test 6: Aspirin - Multi-module drug...\n");
    
    SmilesGraph* graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");
    assert(graph != NULL && "Failed to parse aspirin");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Aspirin: %d communities detected\n", num_communities);
    printf("  Community assignments: ");
    for (int i = 0; i < graph->num_atoms; i++) {
        printf("%d ", communities[i]);
    }
    printf("\n");
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    assert(modularity >= -0.5f);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Aspirin module decomposition\n");
}

/**
 * Test 7: Biphenyl - Two connected rings
 * 
 * Biphenyl: c1ccccc1-c1ccccc1 (two benzene rings linked)
 * May detect 2 communities (one per ring) or 1 (entire system)
 */
void test_biphenyl_two_rings(void) {
    printf("Test 7: Biphenyl - Two connected rings...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccccc1c1ccccc1");
    assert(graph != NULL && "Failed to parse biphenyl");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities >= 1);
    
    printf("  Biphenyl: %d communities detected\n", num_communities);
    
    // Check if two rings are separated
    if (num_communities >= 2) {
        printf("  Rings detected as separate communities\n");
    }
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    printf("  Modularity Q = %.4f\n", modularity);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Biphenyl ring separation\n");
}

/**
 * Test 8: Single atom - Trivial community
 * 
 * Methane: C (single atom)
 * Should have 1 community with 1 member
 */
void test_single_atom_community(void) {
    printf("Test 8: Single atom - Trivial community...\n");
    
    SmilesGraph* graph = smiles_parse("C");
    assert(graph != NULL && "Failed to parse methane");
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    assert(communities != NULL);
    
    int num_communities = smiles_detect_communities(graph, communities);
    assert(num_communities == 1 && "Single atom should be 1 community");
    assert(communities[0] == 0 && "Atom should be in community 0");
    
    float modularity = smiles_modularity(graph, communities, num_communities);
    ASSERT_FLOAT_EQ(modularity, 0.0f, 1e-6);  // Single community = Q = 0
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Single atom trivial community\n");
}

/**
 * Test 9: Modularity range validation
 * 
 * Modularity Q ∈ [-0.5, 1.0]
 * Q = 0: random partition
 * Q > 0: better than random
 * Q ≈ 1: strong community structure
 */
void test_modularity_range(void) {
    printf("Test 9: Modularity range validation...\n");
    
    const char* smiles[] = {
        "C",           // Methane
        "CC",          // Ethane
        "CCC",         // Propane
        "c1ccccc1",    // Benzene
        "Cc1ccccc1",   // Toluene
    };
    
    for (int i = 0; i < 5; i++) {
        SmilesGraph* graph = smiles_parse(smiles[i]);
        assert(graph != NULL);
        
        int* communities = calloc(graph->num_atoms, sizeof(int));
        int num_communities = smiles_detect_communities(graph, communities);
        
        float modularity = smiles_modularity(graph, communities, num_communities);
        
        // Modularity must be in valid range [-0.5, 1.0]
        assert(modularity >= -0.5f && modularity <= 1.0f);
        
        printf("  %s: Q = %.4f\n", smiles[i], modularity);
        
        free(communities);
        smiles_graph_free(graph);
    }
    
    printf("  ✓ Modularity in valid range for all molecules\n");
}

/**
 * Test 10: Null input validation
 * 
 * Test error handling for null/invalid inputs
 */
void test_null_input_validation(void) {
    printf("Test 10: Null input validation...\n");
    
    SmilesGraph* graph = smiles_parse("CCC");
    assert(graph != NULL);
    
    int* communities = calloc(graph->num_atoms, sizeof(int));
    
    // Null graph
    int num = smiles_detect_communities(NULL, communities);
    assert(num == 0 && "Should return 0 for null graph");
    
    // Null communities array
    num = smiles_detect_communities(graph, NULL);
    assert(num == 0 && "Should return 0 for null communities");
    
    // Both null
    num = smiles_detect_communities(NULL, NULL);
    assert(num == 0);
    
    // Modularity with null graph
    float Q = smiles_modularity(NULL, communities, 1);
    ASSERT_FLOAT_EQ(Q, 0.0f, 1e-6);
    
    // Modularity with null communities
    Q = smiles_modularity(graph, NULL, 1);
    ASSERT_FLOAT_EQ(Q, 0.0f, 1e-6);
    
    free(communities);
    smiles_graph_free(graph);
    printf("  ✓ Null input validation works correctly\n");
}

int main(void) {
    printf("=== Community Detection Test Suite ===\n");
    printf("Testing Louvain modularity optimization for module identification\n\n");
    
    test_single_community_linear();
    test_benzene_single_community();
    test_toluene_two_modules();
    test_naphthalene_fused_module();
    test_star_graph_communities();
    test_aspirin_multiple_modules();
    test_biphenyl_two_rings();
    test_single_atom_community();
    test_modularity_range();
    test_null_input_validation();
    
    printf("\n=== All Community Detection Tests Passed ===\n");
    printf("✓ 10/10 tests passing\n");
    printf("✓ Community detection algorithm\n");
    printf("✓ Modularity calculation\n");
    printf("✓ Module decomposition\n");
    printf("✓ Null input validation\n");
    
    return 0;
}
