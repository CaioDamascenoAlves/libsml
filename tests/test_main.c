/*
 * test_main.c - Runner de testes unitários
 * 
 * Testes básicos para validar o parser SMILES
 */

#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#include <stdio.h>
#include <assert.h>

void test_parse_simple_molecule() {
    printf("Test: Parse CCO (Etanol)... ");
    
    SmilesGraph* g = smiles_parse("CCO");
    assert(g != NULL);
    assert(g->num_atoms == 3);
    
    smiles_graph_free(g);
    printf("OK\n");
}

void test_parse_empty_string() {
    printf("Test: Parse empty string... ");
    
    SmilesGraph* g = smiles_parse("");
    assert(g == NULL);
    
    printf("OK\n");
}

void test_atom_count() {
    printf("Test: Atom count... ");

    SmilesGraph* g = smiles_parse("CCCCCC");
    assert(smiles_atom_count(g) == 6);

    smiles_graph_free(g);
    printf("OK\n");
}

/* ===== TOKENIZER TESTS (TDD) ===== */

void test_tokenizer_single_atom() {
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

void test_tokenizer_multi_char_atom() {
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

void test_tokenizer_bonds() {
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

void test_tokenizer_branches() {
    printf("Test: Tokenizer branches ( and )... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "()");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BRANCH_OPEN);

    token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_BRANCH_CLOSE);

    printf("OK\n");
}

void test_tokenizer_ring_closure() {
    printf("Test: Tokenizer ring closure (1-9)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "1");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 1);

    printf("OK\n");
}

void test_tokenizer_ring_closure_double_digit() {
    printf("Test: Tokenizer ring closure (%%10-%%99)... ");

    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, "%12");

    SmilesToken token = smiles_tokenizer_next(&tokenizer);
    assert(token.type == SMILES_TOKEN_RING_CLOSURE);
    assert(token.ring_number == 12);

    printf("OK\n");
}

void test_tokenizer_ethanol() {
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

void test_tokenizer_benzene() {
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

int main() {
    printf("=== Running libsml Tests ===\n\n");

    /* Parser tests */
    test_parse_simple_molecule();
    test_parse_empty_string();
    test_atom_count();

    printf("\n");

    /* Tokenizer tests (TDD) */
    test_tokenizer_single_atom();
    test_tokenizer_multi_char_atom();
    test_tokenizer_bonds();
    test_tokenizer_branches();
    test_tokenizer_ring_closure();
    test_tokenizer_ring_closure_double_digit();
    test_tokenizer_ethanol();
    test_tokenizer_benzene();

    printf("\nAll tests passed!\n");
    return 0;
}
