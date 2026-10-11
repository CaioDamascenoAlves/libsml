/**
 * @file test_rare_metals.c
 * @brief Unit tests for rare-metal bracket elements (Ga, Gd).
 *
 * Regression coverage for the element-table gap exposed after the
 * multi-fragment fix: [68Ga+3] (ChEMBL) and [Gd+3] (ChEMBL 100k) fragments
 * were reached once '.' separators stopped truncating trailing fragments.
 */

#include <stdio.h>
#include <assert.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

/* Gallium: bracket atom with charge, group 13 (trivalent). */
void test_gallium(void) {
    printf("Test: Gallium [Ga+3]... ");
    SmilesGraph* g = smiles_parse("[Ga+3]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_Ga);
    assert(g->atoms[0].charge == 3);
    smiles_graph_free(g);
    printf("OK\n");
}

/* Gallium with isotope, as it appears in ChEMBL ([68Ga+3]). */
void test_gallium_isotope(void) {
    printf("Test: Gallium isotope [68Ga+3]... ");
    SmilesGraph* g = smiles_parse("[68Ga+3]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_Ga);
    smiles_graph_free(g);
    printf("OK\n");
}

/* Gadolinium: lanthanide (trivalent). */
void test_gadolinium(void) {
    printf("Test: Gadolinium [Gd+3]... ");
    SmilesGraph* g = smiles_parse("[Gd+3]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_Gd);
    assert(g->atoms[0].charge == 3);
    smiles_graph_free(g);
    printf("OK\n");
}

/* A Gd salt (multi-fragment) must parse both fragments now. */
void test_gadolinium_salt(void) {
    printf("Test: Gd salt [Gd+3].[OH-]... ");
    SmilesGraph* g = smiles_parse("[Gd+3].[OH-]");
    assert(g != NULL);
    assert(g->num_atoms == 2);
    smiles_graph_free(g);
    printf("OK\n");
}

int main(void) {
    printf("=== Rare-Metal Element Tests (Ga, Gd) ===\n\n");

    test_gallium();
    test_gallium_isotope();
    test_gadolinium();
    test_gadolinium_salt();

    printf("\n=== All rare-metal tests passed! ===\n");
    return 0;
}
