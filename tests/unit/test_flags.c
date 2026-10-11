/*
 * test_flags.c - Testes para as flags de validação do parser
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include <stdio.h>
#include <assert.h>

void test_syntax_only_accepts_invalid_valence(void) {
    printf("Test: SMILES_PARSE_SYNTAX_ONLY accepts invalid valence... ");
    
    /* C(=O)(=O)C is syntactically valid but chemically invalid (hypervalent carbon) */
    const char* hypervalent_carbon = "C(=O)(=O)C";
    SmilesGraph* g = smiles_parse_ex(hypervalent_carbon, SMILES_PARSE_SYNTAX_ONLY);
    
    assert(g != NULL);
    assert(g->num_atoms == 4);
    
    smiles_graph_free(g);
    printf("OK\n");
}

void test_validate_valence_rejects_invalid(void) {
    printf("Test: SMILES_PARSE_VALIDATE_VALENCE rejects invalid valence... ");

    const char* hypervalent_carbon = "C(=O)(=O)C";
    SmilesGraph* g = smiles_parse_ex(hypervalent_carbon, SMILES_PARSE_VALIDATE_VALENCE);

    assert(g == NULL);

    printf("OK\n");
}

void test_full_validation_rejects_invalid(void) {
    printf("Test: SMILES_PARSE_FULL_VALIDATION rejects invalid valence... ");

    const char* hypervalent_carbon = "C(=O)(=O)C";
    SmilesGraph* g = smiles_parse(hypervalent_carbon); /* smiles_parse defaults to full validation */

    assert(g == NULL);

    printf("OK\n");
}

void test_detect_rings_flag(void) {
    printf("Test: SMILES_PARSE_DETECT_RINGS finds rings... ");

    const char* benzene = "c1ccccc1";
    SmilesGraph* g = smiles_parse_ex(benzene, SMILES_PARSE_DETECT_RINGS);

    assert(g != NULL);
    assert(g->ring_count == 1);
    assert(g->ring_sizes[0] == 6);
    
    smiles_graph_free(g);
    printf("OK\n");
}

void test_syntax_only_ignores_rings(void) {
    printf("Test: SMILES_PARSE_SYNTAX_ONLY ignores rings... ");

    const char* benzene = "c1ccccc1";
    SmilesGraph* g = smiles_parse_ex(benzene, SMILES_PARSE_SYNTAX_ONLY);

    assert(g != NULL);
    /* Ring detection should not have run */
    assert(g->ring_count == 0);
    assert(g->ring_sizes == NULL);
    
    smiles_graph_free(g);
    printf("OK\n");
}

int main(void) {
    printf("=== Running Parser Flags Tests ===\n\n");

    test_syntax_only_accepts_invalid_valence();
    test_validate_valence_rejects_invalid();
    test_full_validation_rejects_invalid();
    test_detect_rings_flag();
    test_syntax_only_ignores_rings();

    printf("\nAll parser flags tests passed!\n");
    return 0;
}
