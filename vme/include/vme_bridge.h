#ifndef VME_BRIDGE_H
#define VME_BRIDGE_H

#include "vme_protocol.h"

// Forward declaration to avoid including the massive smiles.h here
typedef struct SmilesGraph SmilesGraph;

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
);

#endif /* VME_BRIDGE_H */
