/*
 * test_isotopes.c - Testes unitários para parsing de isótopos
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

void test_simple_isotope(void) {
    printf("Test: Simple isotope [13C]... ");
    SmilesGraph* g = smiles_parse("[13C]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_C);
    assert(g->atoms[0].isotope == 13);
    smiles_graph_free(g);
    printf("OK\n");
}

void test_deuterium(void) {
    printf("Test: Deuterium [2H]... ");
    SmilesGraph* g = smiles_parse("[2H]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].isotope == 2);
    // O tipo do átomo de hidrogênio pode ser tratado como UNKNOWN ou um tipo específico
    // Por enquanto, apenas verificamos o isótopo.
    smiles_graph_free(g);
    printf("OK\n");
}

void test_isotope_in_molecule(void) {
    printf("Test: Isotope in molecule C[14C]C... ");
    SmilesGraph* g = smiles_parse("C[14C]C");
    assert(g != NULL);
    assert(g->num_atoms == 3);
    assert(g->atoms[0].type == SMILES_ATOM_C && g->atoms[0].isotope == 0);
    assert(g->atoms[1].type == SMILES_ATOM_C && g->atoms[1].isotope == 14);
    assert(g->atoms[2].type == SMILES_ATOM_C && g->atoms[2].isotope == 0);
    smiles_graph_free(g);
    printf("OK\n");
}

void test_isotope_with_charge(void) {
    printf("Test: Isotope with charge [15N+]... ");
    SmilesGraph* g = smiles_parse("[15N+]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_N);
    assert(g->atoms[0].isotope == 15);
    assert(g->atoms[0].charge == 1);
    smiles_graph_free(g);
    printf("OK\n");
}

void test_isotope_with_hydrogens(void) {
    printf("Test: Isotope with explicit hydrogens [13CH4]... ");
    SmilesGraph* g = smiles_parse("[13CH4]");
    assert(g != NULL);
    assert(g->num_atoms == 1);
    assert(g->atoms[0].type == SMILES_ATOM_C);
    assert(g->atoms[0].isotope == 13);
    assert(g->atoms[0].hydrogen_count == 4);
    smiles_graph_free(g);
    printf("OK\n");
}

void test_isotope_with_stereochemistry(void) {
    printf("Test: Isotope with stereochemistry [13C@@H](F)Cl... ");
    SmilesGraph* g = smiles_parse("[13C@@H](F)Cl");
    assert(g != NULL);
    assert(g->num_atoms == 3); // C, F, Cl. O H é implícito.
    assert(g->atoms[0].type == SMILES_ATOM_C);
    assert(g->atoms[0].isotope == 13);
    assert(g->atoms[0].stereochemistry == SMILES_STEREO_TETRA_CCW);
    assert(g->atoms[0].hydrogen_count == 1);
    smiles_graph_free(g);
    printf("OK\n");
}

int main(void) {
    printf("=== Running Isotope Parsing Tests ===\n\n");

    test_simple_isotope();
    test_deuterium();
    test_isotope_in_molecule();
    test_isotope_with_charge();
    test_isotope_with_hydrogens();
    test_isotope_with_stereochemistry();

    printf("\nAll isotope tests passed!\n");
    return 0;
}
