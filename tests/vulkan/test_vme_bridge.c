#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "../../vme/include/vme_bridge.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

SmilesGraph* create_mock_graph(int num_atoms, SmilesAtomType start_type) {
    SmilesGraph* g = calloc(1, sizeof(SmilesGraph));
    g->num_atoms = num_atoms;
    g->atoms = calloc(num_atoms, sizeof(SmilesAtom));
    for (int i = 0; i < num_atoms; i++) {
        g->atoms[i].type = (SmilesAtomType)(start_type + i);
    }
    return g;
}

int main() {
    printf("Teste: VME Bridge (CPU -> GPU Serialization)...\n");

    const int BATCH_SIZE = 3;
    SmilesGraph* graphs[3];
    
    graphs[0] = create_mock_graph(2, SMILES_ATOM_C);
    graphs[1] = create_mock_graph(3, SMILES_ATOM_O);
    graphs[2] = create_mock_graph(1, SMILES_ATOM_F);

    int* mapped_atoms = calloc(100, sizeof(int));
    VmeMoleculeMeta* mapped_meta = calloc(10, sizeof(VmeMoleculeMeta));
    int atom_offset = 0;

    int total_atoms = vme_bridge_transfer(graphs, BATCH_SIZE, mapped_atoms, mapped_meta, &atom_offset);

    printf("Total Atoms: %d (Expected 6)\n", total_atoms);
    assert(total_atoms == 6);
    assert(atom_offset == 6);

    printf("Verificando Metadados...\n");
    assert(mapped_meta[0].atom_offset == 0);
    assert(mapped_meta[0].atom_count == 2);
    assert(mapped_meta[1].atom_offset == 2);
    assert(mapped_meta[1].atom_count == 3);
    assert(mapped_meta[2].atom_offset == 5);
    assert(mapped_meta[2].atom_count == 1);

    printf("Verificando Atoms Flat...\n");
    assert(mapped_atoms[0] == SMILES_ATOM_C);
    assert(mapped_atoms[1] == SMILES_ATOM_N);
    assert(mapped_atoms[2] == SMILES_ATOM_O);
    assert(mapped_atoms[3] == SMILES_ATOM_S);
    assert(mapped_atoms[4] == SMILES_ATOM_P);
    assert(mapped_atoms[5] == SMILES_ATOM_F);

    printf("Sucesso: Bridge transferiu os dados corretamente.\n");

    free(mapped_atoms);
    free(mapped_meta);
    for(int i=0; i<3; i++) {
        free(graphs[i]->atoms);
        free(graphs[i]);
    }

    return 0;
}
