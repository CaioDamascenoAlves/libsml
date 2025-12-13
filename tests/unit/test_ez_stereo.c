/*
 * test_ez_stereo.c - Testes unitários para estereoquímica E/Z em ligações duplas
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

void test_ez_stereo_trans() {
    printf("Test: E/Z Stereochemistry (trans) F/C=C/F... ");
    SmilesGraph* g = smiles_parse("F/C=C/F");
    assert(g != NULL);
    assert(g->num_atoms == 4); // F, C, C, F
    assert(g->num_edges == 6); // F-C, C=C, C-F (bidirecional)

    // A ligação dupla está entre o átomo 1 (C) e o átomo 2 (C)
    // Precisamos encontrar a ligação relevante no CSR
    SmilesBondType bond_c_c = SMILES_BOND_UNDEFINED;
    SmilesBondStereo stereo_c_c = SMILES_BOND_STEREO_NONE;

    // Achar a ligação entre os dois carbonos
    for (int i = g->row_ptr[1]; i < g->row_ptr[2]; i++) { // Vizinhos do C1
        if (g->col_indices[i] == 2) { // Encontrou C2 como vizinho
            bond_c_c = g->bond_types[i];
            stereo_c_c = g->bond_stereos[i];
            break;
        }
    }
    
    assert(bond_c_c == SMILES_BOND_DOUBLE);
    // Para F/C=C/F, ambas as direções são UP, o que indica trans.
    // O parser deve armazenar a direcionalidade correta para as ligações que definem o E/Z.
    // Por enquanto, apenas verificamos que o stereo foi capturado. A interpretação E/Z é mais complexa.
    assert(stereo_c_c != SMILES_BOND_STEREO_NONE); 

    smiles_graph_free(g);
    printf("OK\n");
}

void test_ez_stereo_cis() {
    printf("Test: E/Z Stereochemistry (cis) F/C=C\\F... ");
    SmilesGraph* g = smiles_parse("F/C=C\\F");
    assert(g != NULL);
    assert(g->num_atoms == 4); // F, C, C, F
    assert(g->num_edges == 6); // F-C, C=C, C-F (bidirecional)

    SmilesBondType bond_c_c = SMILES_BOND_UNDEFINED;
    SmilesBondStereo stereo_c_c = SMILES_BOND_STEREO_NONE;

    // Achar a ligação entre os dois carbonos
    for (int i = g->row_ptr[1]; i < g->row_ptr[2]; i++) { // Vizinhos do C1
        if (g->col_indices[i] == 2) { // Encontrou C2 como vizinho
            bond_c_c = g->bond_types[i];
            stereo_c_c = g->bond_stereos[i];
            break;
        }
    }
    
    assert(bond_c_c == SMILES_BOND_DOUBLE);
    // Para F/C=C\F, a direcionalidade deve ser capturada.
    assert(stereo_c_c != SMILES_BOND_STEREO_NONE);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_ez_stereo_mixed_bonds() {
    printf("Test: E/Z Stereochemistry (mixed bonds) C/C(Br)=C/C... ");
    SmilesGraph* g = smiles_parse("C/C(Br)=C/C");
    assert(g != NULL);
    assert(g->num_atoms == 5); // C, C, Br, C, C
    assert(g->num_edges == 8);

    // A ligação dupla está entre o átomo 1 (C) e o átomo 3 (C)
    SmilesBondType bond_c1_c3 = 0;
    SmilesBondStereo stereo_c1_c3 = SMILES_BOND_STEREO_NONE;

    // Achar a ligação entre C1 e C3
    for (int i = g->row_ptr[1]; i < g->row_ptr[2]; i++) { // Vizinhos do C1
        if (g->col_indices[i] == 3) { // Encontrou C3 como vizinho
            bond_c1_c3 = g->bond_types[i];
            stereo_c1_c3 = g->bond_stereos[i];
            break;
        }
    }

    assert(bond_c1_c3 == SMILES_BOND_DOUBLE);
    assert(stereo_c1_c3 != SMILES_BOND_STEREO_NONE);

    smiles_graph_free(g);
    printf("OK\n");
}

void test_ez_stereo_no_stereo() {
    printf("Test: E/Z Stereochemistry (no stereo) C=C... ");
    SmilesGraph* g = smiles_parse("C=C");
    assert(g != NULL);
    assert(g->num_atoms == 2);
    assert(g->num_edges == 2);

    SmilesBondType bond_c_c = 0;
    SmilesBondStereo stereo_c_c = SMILES_BOND_STEREO_NONE;

    // Achar a ligação entre os dois carbonos
    for (int i = g->row_ptr[0]; i < g->row_ptr[1]; i++) { // Vizinhos do C0
        if (g->col_indices[i] == 1) { // Encontrou C1 como vizinho
            bond_c_c = g->bond_types[i];
            stereo_c_c = g->bond_stereos[i];
            break;
        }
    }
    
    assert(bond_c_c == SMILES_BOND_DOUBLE);
    assert(stereo_c_c == SMILES_BOND_STEREO_NONE); // Não deve ter estereoquímica direcional

    smiles_graph_free(g);
    printf("OK\n");
}


int main() {
    printf("=== Running E/Z Stereochemistry Tests ===\n\n");

    test_ez_stereo_trans();
    test_ez_stereo_cis();
    test_ez_stereo_mixed_bonds();
    test_ez_stereo_no_stereo();

    printf("\nAll E/Z stereochemistry tests passed!\n");
    return 0;
}
