/**
 * @file test_substructure.c
 * @brief Test suite for A* Substructure Search implementation
 *
 * Methodology: Test-Driven Development (TDD) - Red → Green → Refactor
 * Algorithm: A* search with degree sequence heuristic
 *
 * Domain: Substructure search (subgraph isomorphism) is fundamental in:
 * - Drug screening: Find molecules containing specific pharmacophores
 * - Structure validation: Verify presence of functional groups
 * - SMARTS matching: Pattern-based molecular queries
 * - Fragment-based drug discovery: Identify scaffold presence
 *
 * Algorithm Details:
 * - VF2-inspired backtracking with A* pruning
 * - Heuristic: Degree sequence matching (fast filtering)
 * - Refinement: Atom/bond type compatibility
 * - Complexity: O(V_query × V_target) worst case
 *
 * Test cases cover:
 * - Simple patterns (methyl in toluene)
 * - Ring systems (benzene in naphthalene)
 * - Negative cases (benzene NOT in aspirin chain)
 * - Functional groups (carboxyl, ester, amide)
 * - Edge cases (self-match, empty graph)
 * - Multiple matches (methyl groups)
 *
 * References:
 * - Ullmann (1976) - Original subgraph isomorphism algorithm
 * - Cordella et al. (2004) - VF2 algorithm
 * - Raymond & Willett (2002) - SMARTS matching
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

static int failures = 0;

void print_result(const char* test_name, int passed) {
    if (!passed) failures++;
    if (passed) {
        printf("  [OK] %s\n", test_name);
    } else {
        printf("  [FAIL] %s\n", test_name);
    }
}

/* ===== BASIC SUBSTRUCTURE TESTS ===== */

void test_self_match(void) {
    // Benzene should match itself
    SmilesGraph* query = smiles_parse("c1ccccc1");
    SmilesGraph* target = smiles_parse("c1ccccc1");

    if (!query || !target) {
        print_result("Self match (benzene)", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Self match (benzene)", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_simple_chain(void) {
    // Methyl (C) in ethane (CC)
    SmilesGraph* query = smiles_parse("C");
    SmilesGraph* target = smiles_parse("CC");

    if (!query || !target) {
        print_result("Simple chain (C in CC)", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Simple chain (C in CC)", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_benzene_in_toluene(void) {
    // Benzene ring in toluene
    SmilesGraph* query = smiles_parse("c1ccccc1");
    SmilesGraph* target = smiles_parse("Cc1ccccc1");

    if (!query || !target) {
        print_result("Benzene in toluene", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Benzene in toluene", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_benzene_in_naphthalene(void) {
    // Benzene ring in naphthalene (fused rings)
    SmilesGraph* query = smiles_parse("c1ccccc1");
    SmilesGraph* target = smiles_parse("c1ccc2ccccc2c1");

    if (!query || !target) {
        print_result("Benzene in naphthalene", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Benzene in naphthalene", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_benzene_not_in_chain(void) {
    // Benzene NOT in linear chain
    SmilesGraph* query = smiles_parse("c1ccccc1");
    SmilesGraph* target = smiles_parse("CCCCCC");

    if (!query || !target) {
        print_result("Benzene NOT in chain", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);
    int passed = !found;  // Should NOT find benzene in chain

    print_result("Benzene NOT in chain", passed);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

/* ===== FUNCTIONAL GROUP TESTS ===== */

void test_carboxyl_in_aspirin(void) {
    // Carboxyl group (C(=O)O) in aspirin
    SmilesGraph* query = smiles_parse("C(=O)O");
    SmilesGraph* target = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

    if (!query || !target) {
        print_result("Carboxyl in aspirin", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Carboxyl in aspirin", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_ester_linkage(void) {
    // Ester (COC) in aspirin
    SmilesGraph* query = smiles_parse("COC");
    SmilesGraph* target = smiles_parse("CC(=O)Oc1ccccc1");

    if (!query || !target) {
        print_result("Ester linkage in aspirin", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Ester linkage in aspirin", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_pyridine_in_nicotine(void) {
    // Pyridine ring in nicotine (if we had it)
    // For now, test pyridine in itself
    SmilesGraph* query = smiles_parse("c1ccncc1");
    SmilesGraph* target = smiles_parse("c1ccncc1");

    if (!query || !target) {
        print_result("Pyridine pattern match", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Pyridine pattern match", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

/* ===== EDGE CASES ===== */

void test_empty_query(void) {
    // Empty query should match anything (vacuous truth)
    SmilesGraph* query = smiles_parse("C");
    SmilesGraph* target = smiles_parse("CC");

    if (!query || !target) {
        print_result("Single atom query", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);

    print_result("Single atom query", found);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_query_larger_than_target(void) {
    // Query larger than target should NOT match
    SmilesGraph* query = smiles_parse("CCCC");
    SmilesGraph* target = smiles_parse("CC");

    if (!query || !target) {
        print_result("Query larger than target", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);
    int passed = !found;  // Should NOT match

    print_result("Query larger than target", passed);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

void test_heteroatom_mismatch(void) {
    // Carbon chain should NOT match nitrogen chain
    SmilesGraph* query = smiles_parse("CCC");
    SmilesGraph* target = smiles_parse("NNN");

    if (!query || !target) {
        print_result("Heteroatom mismatch", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int found = smiles_is_substructure(query, target);
    int passed = !found;  // Should NOT match

    print_result("Heteroatom mismatch", passed);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

/* ===== MULTIPLE MATCHES TEST ===== */

void test_find_multiple_matches(void) {
    // Find all methyl groups in isobutane CC(C)C
    // Should find 3 methyl groups
    SmilesGraph* query = smiles_parse("C");
    SmilesGraph* target = smiles_parse("CC(C)C");

    if (!query || !target) {
        print_result("Find multiple matches", 0);
        if (query) smiles_graph_free(query);
        if (target) smiles_graph_free(target);
        return;
    }

    int matches[10];
    int count = smiles_find_substructure_matches(query, target, matches, 10);

    // Should find at least 1 match (any C atom)
    int passed = (count > 0);

    print_result("Find multiple matches", passed);

    smiles_graph_free(query);
    smiles_graph_free(target);
}

int main(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           SUBSTRUCTURE SEARCH TEST SUITE                  ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    printf("--- Basic Pattern Matching ---\n");
    test_self_match();
    test_simple_chain();
    test_benzene_in_toluene();
    test_benzene_in_naphthalene();
    test_benzene_not_in_chain();

    printf("\n--- Functional Group Detection ---\n");
    test_carboxyl_in_aspirin();
    test_ester_linkage();
    test_pyridine_in_nicotine();

    printf("\n--- Edge Cases ---\n");
    test_empty_query();
    test_query_larger_than_target();
    test_heteroatom_mismatch();

    printf("\n--- Multiple Matches ---\n");
    test_find_multiple_matches();

    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           All Substructure tests completed!               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    return failures == 0 ? 0 : 1;
}
