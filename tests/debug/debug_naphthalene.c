#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>

int main() {
    printf("Debug: Naphthalene (c1ccc2ccccc2c1)\\n\\n");

    SmilesGraph* g = smiles_parse("c1ccc2ccccc2c1");
    if (!g) {
        printf("ERROR: Failed to parse - likely valence issue\\n");
        return 1;
    }

    printf("SUCCESS: Naphthalene parsed correctly\\n");
    printf("Num atoms: %d\\n", g->num_atoms);
    printf("Num edges: %d\\n", g->num_edges);

    smiles_graph_free(g);
    return 0;
}
