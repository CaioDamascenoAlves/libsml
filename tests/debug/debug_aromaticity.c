#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>

int main() {
    printf("Debug: Benzene (c1ccccc1)\n");

    SmilesGraph* g = smiles_parse("c1ccccc1");
    if (!g) {
        printf("ERROR: Failed to parse\n");
        return 1;
    }

    printf("Num atoms: %d\n", g->num_atoms);
    printf("Num edges: %d\n", g->num_edges);

    // Check bonds
    printf("\nBond types:\n");
    for (int i = 0; i < g->num_atoms; i++) {
        printf("Atom %d:\n", i);
        for (int edge_idx = g->row_ptr[i]; edge_idx < g->row_ptr[i + 1]; edge_idx++) {
            int neighbor = g->col_indices[edge_idx];
            int bond_type = g->bond_types[edge_idx];
            printf("  -> Atom %d, bond type: %d", neighbor, bond_type);
            if (bond_type == SMILES_BOND_AROMATIC) printf(" (AROMATIC)");
            else if (bond_type == SMILES_BOND_SINGLE) printf(" (SINGLE)");
            printf("\n");
        }
    }

    // Detect rings
    printf("\nDetecting rings...\n");
    smiles_detect_rings(g);
    printf("Ring count: %d\n", g->ring_count);
    if (g->ring_count > 0) {
        printf("Ring 0 size: %d\n", g->ring_sizes[0]);
    }

    // Detect aromaticity
    printf("\nDetecting aromaticity...\n");
    int result = smiles_detect_aromaticity(g);
    printf("Result: %d\n", result);

    printf("\nAromaticity status:\n");
    for (int i = 0; i < g->num_atoms; i++) {
        printf("Atom %d: %d", i, g->atoms[i].is_aromatic);
        if (g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE) printf(" (AROMATIC)");
        else if (g->atoms[i].is_aromatic == SMILES_AROMATIC_NONE) printf(" (NOT AROMATIC)");
        printf("\n");
    }

    smiles_graph_free(g);
    return 0;
}
