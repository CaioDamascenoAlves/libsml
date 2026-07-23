#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"

int main() {
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");  // Aspirin
    
    if (!g) {
        printf("Failed to parse aspirin\n");
        return 1;
    }
    
    float H = smiles_molecular_entropy(g);
    const char* complexity = smiles_classify_complexity(g);
    
    printf("Aspirin: %d atoms\n", g->num_atoms);
    printf("Entropy: %.4f bits\n", H);
    printf("Classification: %s\n", complexity);
    
    // Count atom types
    int C = 0, O = 0;
    for (int i = 0; i < g->num_atoms; i++) {
        if (g->atoms[i].type == SMILES_ATOM_C) C++;
        if (g->atoms[i].type == SMILES_ATOM_O) O++;
    }
    printf("Atom counts: C=%d, O=%d\n", C, O);
    
    smiles_graph_free(g);
    return 0;
}
