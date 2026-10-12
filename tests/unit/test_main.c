/*
 * test_main.c - Runner de testes unitários
 * 
 * Testes básicos para validar o parser SMILES
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

void test_parse_simple_molecule(void) {
    printf("Test: Parse CCO (Etanol)... ");

    SmilesGraph* g = smiles_parse("CCO");
    assert(g != NULL);
    assert(g->num_atoms == 3);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parse_empty_string(void) {
    printf("Test: Parse empty string... ");
    
    SmilesGraph* g = smiles_parse("");
    assert(g == NULL);
    
    printf("OK\n");
}

void test_atom_count(void) {
    printf("Test: Atom count... ");

    SmilesGraph* g = smiles_parse("CCCCCC");
    assert(smiles_atom_count(g) == 6);

    smiles_graph_free(g);
    printf("OK\n");
}

/* ===== PARSER TESTS (CSR Graph Construction) ===== */

void test_parser_single_bond_implicit(void) {
    printf("Test: Parser CC (ethane) with implicit single bond... ");

    SmilesGraph* g = smiles_parse("CC");
    assert(g != NULL);
    assert(g->num_atoms == 2);
    assert(g->num_edges == 2);  /* Bidirectional: C0-C1 and C1-C0 */

    /* Check CSR structure */
    assert(g->row_ptr != NULL);
    assert(g->col_indices != NULL);
    assert(g->bond_types != NULL);

    /* C0 has 1 neighbor: C1 */
    assert(g->row_ptr[0] == 0);
    assert(g->row_ptr[1] == 1);
    assert(g->col_indices[0] == 1);
    assert(g->bond_types[0] == SMILES_BOND_SINGLE);

    /* C1 has 1 neighbor: C0 */
    assert(g->row_ptr[2] == 2);
    assert(g->col_indices[1] == 0);
    assert(g->bond_types[1] == SMILES_BOND_SINGLE);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_double_bond_explicit(void) {
    printf("Test: Parser C=C (ethene) with explicit double bond... ");

    SmilesGraph* g = smiles_parse("C=C");
    assert(g != NULL);
    assert(g->num_atoms == 2);
    assert(g->num_edges == 2);

    /* Both edges should be DOUBLE */
    assert(g->bond_types[0] == SMILES_BOND_DOUBLE);
    assert(g->bond_types[1] == SMILES_BOND_DOUBLE);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_triple_bond(void) {
    printf("Test: Parser C#C (ethyne) with triple bond... ");

    SmilesGraph* g = smiles_parse("C#C");
    assert(g != NULL);
    assert(g->num_atoms == 2);
    assert(g->num_edges == 2);

    assert(g->bond_types[0] == SMILES_BOND_TRIPLE);
    assert(g->bond_types[1] == SMILES_BOND_TRIPLE);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_linear_chain(void) {
    printf("Test: Parser CCCC (butane) linear chain... ");

    SmilesGraph* g = smiles_parse("CCCC");
    assert(g != NULL);
    assert(g->num_atoms == 4);
    assert(g->num_edges == 6);  /* 3 bonds × 2 (bidirectional) */

    /* C0 connects to C1 */
    assert(g->col_indices[0] == 1);
    /* C1 connects to C0 and C2 */
    assert(g->row_ptr[2] - g->row_ptr[1] == 2);
    /* C3 connects to C2 */
    assert(g->col_indices[5] == 2);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_branching(void) {
    printf("Test: Parser CC(C)C (isobutane) with branch... ");

    SmilesGraph* g = smiles_parse("CC(C)C");
    assert(g != NULL);
    assert(g->num_atoms == 4);
    assert(g->num_edges == 6);  /* 3 bonds × 2 */

    /* C1 (central) should connect to C0, C2, C3 */
    int c1_degree = g->row_ptr[2] - g->row_ptr[1];
    assert(c1_degree == 3);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_ring_closure(void) {
    printf("Test: Parser C1CCC1 (cyclobutane) with ring... ");

    SmilesGraph* g = smiles_parse("C1CCC1");
    assert(g != NULL);
    assert(g->num_atoms == 4);
    assert(g->num_edges == 8);  /* 4 bonds × 2 (forms a cycle) */

    /* All atoms should have degree 2 in a 4-cycle */
    for (int i = 0; i < 4; i++) {
        int degree = g->row_ptr[i+1] - g->row_ptr[i];
        assert(degree == 2);
    }

    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_benzene(void) {
    printf("Test: Parser c1ccccc1 (benzene) aromatic ring... ");

    SmilesGraph* g = smiles_parse("c1ccccc1");
    assert(g != NULL);
    assert(g->num_atoms == 6);
    assert(g->num_edges == 12);  /* 6 bonds × 2 */

    /* All atoms should have degree 2 in a 6-cycle */
    for (int i = 0; i < 6; i++) {
        int degree = g->row_ptr[i+1] - g->row_ptr[i];
        assert(degree == 2);
    }

    smiles_graph_free(g);
    printf("OK\n");
}

/* ===== PARSER SEMANTIC TESTS ===== */

void test_parser_valence_check(void) {
    printf("Test: Parser C(=O)(=O)C (hypervalent carbon) must fail... ");

    SmilesGraph* g = smiles_parse("C(=O)(=O)C");
    assert(g == NULL);

    printf("OK\n");
}

void test_parser_bracketed_atom_nh4(void) {
    printf("Test: Parser [NH4+] (ammonium) ... ");

    SmilesGraph* g = smiles_parse("[NH4+]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_N);
    assert(g->atoms[0].charge == 1);
    assert(g->atoms[0].hydrogen_count == 4);
    smiles_graph_free(g);
    printf("OK\n");
}

void test_parser_disconnected_components(void) {
    printf("Test: Parser CCO.N (disconnected)... ");

    /* '.' separates disconnected components (salts, counter-ions, mixtures);
     * it must NOT truncate parsing. All fragments accumulate into one graph,
     * with no bond crossing the '.' -- the trailing N is an isolated atom. */
    SmilesGraph* g = smiles_parse("CCO.N");
    assert(g != NULL);
    assert(g->num_atoms == 4); // C, C, O, N (N isolated, no bond to O)
    assert(g->atoms[0].type == SMILES_ATOM_C);
    assert(g->atoms[1].type == SMILES_ATOM_C);
    assert(g->atoms[2].type == SMILES_ATOM_O);
    assert(g->atoms[3].type == SMILES_ATOM_N);
    // N must be isolated: no edge crosses the '.' separator
    int n_degree = g->row_ptr[4] - g->row_ptr[3];
    assert(n_degree == 0);
    smiles_graph_free(g);
    printf("OK\n");
}


/* ===== TOKENIZER TESTS (TDD) ===== */

void test_tokenizer_single_atom(void) {
    printf("Test: Tokenizer single atom... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "C");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    assert(token.length == 1);
    assert(token.start[0] == 'C');

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_EOF);

    printf("OK\n");
}

void test_tokenizer_multi_char_atom(void) {
    printf("Test: Tokenizer multi-char atom (Cl, Br)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "Cl");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    assert(token.length == 2);
    assert(token.start[0] == 'C');
    assert(token.start[1] == 'l');

    printf("OK\n");
}

void test_tokenizer_bonds(void) {
    printf("Test: Tokenizer bonds (-, =, #, :)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "-=#:");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BOND_SINGLE);

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BOND_DOUBLE);

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BOND_TRIPLE);

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BOND_AROMATIC);

    printf("OK\n");
}

void test_tokenizer_branches(void) {
    printf("Test: Tokenizer branches ( and )... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "()");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BRANCH_OPEN);

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BRANCH_CLOSE);

    printf("OK\n");
}

void test_tokenizer_ring_closure(void) {
    printf("Test: Tokenizer ring closure (1-9)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "1");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 1);

    printf("OK\n");
}

void test_tokenizer_ring_closure_double_digit(void) {
    printf("Test: Tokenizer ring closure (%%10-%%99)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "%12");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 12);

    printf("OK\n");
}

void test_tokenizer_ethanol(void) {
    printf("Test: Tokenizer CCO (ethanol)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "CCO");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    assert(token.start[0] == 'C');

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    assert(token.start[0] == 'C');

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    assert(token.start[0] == 'O');

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_EOF);

    printf("OK\n");
}

void test_tokenizer_benzene(void) {
    printf("Test: Tokenizer c1ccccc1 (benzene)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "c1ccccc1");

    /* c */
    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);

    /* 1 */
    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 1);

    /* c c c c c */
    for (int i = 0; i < 5; i++) {
        token = smiles_tokenizer_next(&tokenizer);
        assert(token.type == SMILES_TOKEN_ATOM_ORGANIC);
    }

    /* 1 */
    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 1);

    printf("OK\n");
}

/* ===== CANONICALIZATION TESTS ===== */

void test_canonicalize_simple(void) {
    printf("Test: Canonicalize simple molecule... ");

    char* canonical = smiles_canonicalize("CC");
    assert(canonical != NULL);
    assert(strcmp(canonical, "CC") == 0);
    smiles_free_string(canonical);

    printf("OK\n");
}

void test_canonicalize_isomers(void) {
    printf("Test: Canonicalize produces consistent output... ");

    /* Same input should produce same output */
    char* canon1 = smiles_canonicalize("CCO");
    char* canon2 = smiles_canonicalize("CCO");

    assert(canon1 != NULL);
    assert(canon2 != NULL);
    assert(strcmp(canon1, canon2) == 0);

    smiles_free_string(canon1);
    smiles_free_string(canon2);

    printf("OK\n");
}

void test_canonicalize_branching(void) {
    printf("Test: Canonicalize handles branching... ");

    /* Should generate valid output for branched molecules */
    char* canon1 = smiles_canonicalize("CC(C)C");

    assert(canon1 != NULL);
    assert(strlen(canon1) == 4);  /* Should have 4 carbons */

    smiles_free_string(canon1);

    printf("OK\n");
}

void test_canonicalize_ring(void) {
    printf("Test: Canonicalize handles rings... ");

    /* Should generate valid output for rings */
    char* canon1 = smiles_canonicalize("C1CC1");

    assert(canon1 != NULL);
    assert(strlen(canon1) == 3);  /* Should have 3 carbons */

    smiles_free_string(canon1);

    printf("OK\n");
}

static void test_version_macros(void) {
    char buf[32];
    snprintf(buf, sizeof buf, "%d.%d.%d",
             SMILES_VERSION_MAJOR, SMILES_VERSION_MINOR, SMILES_VERSION_PATCH);
    assert(strcmp(buf, SMILES_VERSION_STRING) == 0);
    printf("  [OK] version macros (%s)\n", SMILES_VERSION_STRING);
}

int main(void) {
    test_version_macros();
    printf("=== Running libsml Tests ===\n\n");

    /* Old parser tests */
    test_parse_simple_molecule();
    test_parse_empty_string();
    test_atom_count();

    printf("\n--- Parser CSR Graph Tests ---\n");
    test_parser_single_bond_implicit();
    test_parser_double_bond_explicit();
    test_parser_triple_bond();
    test_parser_linear_chain();
    test_parser_branching();
    test_parser_ring_closure();
    test_parser_benzene();

    printf("\n--- Parser Semantic Tests ---\n");
    test_parser_valence_check();
    test_parser_bracketed_atom_nh4();
    test_parser_disconnected_components();

    printf("\n--- Tokenizer Tests ---\n");
    test_tokenizer_single_atom();
    test_tokenizer_multi_char_atom();
    test_tokenizer_bonds();
    test_tokenizer_branches();
    test_tokenizer_ring_closure();
    test_tokenizer_ring_closure_double_digit();
    test_tokenizer_ethanol();
    test_tokenizer_benzene();

    printf("\n--- Canonicalization Tests ---\n");
    test_canonicalize_simple();
    test_canonicalize_isomers();
    test_canonicalize_branching();
    test_canonicalize_ring();

    printf("\nAll tests passed!\n");
    return 0;
}
