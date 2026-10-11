/*
 * test_ez_stereo.c - Testes unitários para estereoquímica E/Z em ligações duplas
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

void test_ez(const char* label, const char* s, SmilesBondStereo expected) {
    printf("Test: E/Z Stereochemistry (%s) %s... ", label, s);
    SmilesGraph* g = smiles_parse(s);
    assert(g != NULL);
    smiles_assign_cip_chirality(g);
    
    SmilesBondStereo found = SMILES_BOND_STEREO_NONE;
    for (int i = 0; i < g->num_atoms; i++) {
        for (int j = g->row_ptr[i]; j < g->row_ptr[i+1]; j++) {
            if (g->bond_types[j] == SMILES_BOND_DOUBLE) {
                found = g->bond_stereos[j];
                break;
            }
        }
        if (found != SMILES_BOND_STEREO_NONE) break;
    }
    
    if (found == expected) {
        printf("OK\n");
    } else {
        printf("FAIL (expected %d, found %d)\n", expected, found);
        // Fail assertion to stop test runner
        assert(found == expected);
    }
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Running E/Z Stereochemistry Tests ===\n\n");

    test_ez("trans", "F/C=C/F", SMILES_BOND_STEREO_TRANS);
    // Uses concatenated string literals to terminate hex escape sequence
    test_ez("cis", "F/C=C\x5C" "F", SMILES_BOND_STEREO_CIS); 
    test_ez("mixed", "C/C(Br)=C/C", SMILES_BOND_STEREO_TRANS);
    test_ez("none", "C=C", SMILES_BOND_STEREO_NONE);

    printf("\nAll E/Z stereochemistry tests passed!\n");
    return 0;
}
