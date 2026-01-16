#include "../include/vme_bridge.h"
#include "../../include/smiles.h"
#include <string.h>

/**
 * @brief Transfers a batch of SmilesGraphs from CPU memory to GPU mapped buffers.
 * 
 * @param graphs Array of pointers to parsed SmilesGraphs.
 * @param count Number of molecules in the batch.
 * @param mapped_atoms Pointer to the mapped atom types buffer (Host Visible).
 * @param mapped_meta Pointer to the mapped metadata buffer (Host Visible).
 * @param global_atom_idx Pointer to current atom offset (updated by function).
 * @return Total number of atoms written to the buffer.
 */
int vme_bridge_transfer(
    SmilesGraph* const * restrict graphs, 
    const int count,
    int* restrict mapped_atoms,
    VmeMoleculeMeta* restrict mapped_meta,
    int* restrict global_atom_idx
) {
    int current_atom_base = *global_atom_idx;
    int total_atoms_batch = 0;

    for (int i = 0; i < count; i++) {
        SmilesGraph* g = graphs[i];
        
        if (!g) {
            // Handle NULL graph (parse error)
            mapped_meta[i].atom_offset = current_atom_base;
            mapped_meta[i].atom_count = 0;
            mapped_meta[i].bond_offset = 0;
            mapped_meta[i].result = -1.0f; // Error flag
            continue;
        }

        // 1. Write Metadata (Sequential Access)
        mapped_meta[i].atom_offset = current_atom_base;
        mapped_meta[i].atom_count = g->num_atoms;
        mapped_meta[i].bond_offset = 0; 
        mapped_meta[i].result = 0.0f;

        // 2. Flatten Atom Types (Scatter/Gather)
        // Accessing g->atoms->type is indirect, but writing to mapped_atoms is linear.
        // Compiler should vectorize this loop.
        SmilesAtom* atoms = g->atoms;
        int num_atoms = g->num_atoms;
        
        for (int j = 0; j < num_atoms; j++) {
            mapped_atoms[current_atom_base + j] = (int)atoms[j].type;
        }

        current_atom_base += num_atoms;
        total_atoms_batch += num_atoms;
    }

    *global_atom_idx = current_atom_base;
    return total_atoms_batch;
}
