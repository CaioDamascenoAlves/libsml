#include "../include/vme_bridge.h"
#include "../../include/smiles.h"
#include <string.h>
#include <stdlib.h>
#include <omp.h>

/**
 * @brief Transfers a batch of SmilesGraphs from CPU memory to GPU mapped buffers.
 *
 * OPTIMIZED VERSION: Uses OpenMP parallelization with prefix sum to eliminate
 * loop-carried dependency on atom offsets.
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
    if (count == 0) {
        return 0;
    }

    // PHASE 1: Prefix Sum - Pré-calcular offsets de átomos (O(n) sequencial, mas rápido)
    // Isso remove a dependência loop-carried do loop principal
    int* atom_offsets = (int*)malloc(count * sizeof(int));
    if (!atom_offsets) {
        // Fallback para versão sequencial em caso de falha de alocação
        int current_atom_base = *global_atom_idx;
        int total_atoms = 0;
        for (int i = 0; i < count; i++) {
            SmilesGraph* g = graphs[i];
            int num_atoms = g ? g->num_atoms : 0;

            mapped_meta[i].atom_offset = current_atom_base;
            mapped_meta[i].atom_count = num_atoms;
            mapped_meta[i].bond_offset = 0;
            mapped_meta[i].result = g ? 0.0f : -1.0f;

            if (g) {
                for (int j = 0; j < num_atoms; j++) {
                    mapped_atoms[current_atom_base + j] = (int)g->atoms[j].type;
                }
            }

            current_atom_base += num_atoms;
            total_atoms += num_atoms;
        }
        *global_atom_idx = current_atom_base;
        return total_atoms;
    }

    // Computar prefix sum dos offsets
    atom_offsets[0] = *global_atom_idx;
    for (int i = 1; i < count; i++) {
        SmilesGraph* g_prev = graphs[i - 1];
        int prev_atoms = g_prev ? g_prev->num_atoms : 0;
        atom_offsets[i] = atom_offsets[i - 1] + prev_atoms;
    }

    // PHASE 2: Parallel Transfer - Loop principal paralelizado
    // Cada iteração é independente pois offsets foram pré-calculados
    // schedule(dynamic, 100): balanceia workload entre threads (moléculas variam em tamanho)
    #pragma omp parallel for schedule(dynamic, 100)
    for (int i = 0; i < count; i++) {
        SmilesGraph* g = graphs[i];
        int base_offset = atom_offsets[i];

        if (!g) {
            // Handle NULL graph (parse error)
            mapped_meta[i].atom_offset = base_offset;
            mapped_meta[i].atom_count = 0;
            mapped_meta[i].bond_offset = 0;
            mapped_meta[i].result = -1.0f; // Error flag
            continue;
        }

        // 1. Write Metadata (Thread-Safe: diferentes índices)
        mapped_meta[i].atom_offset = base_offset;
        mapped_meta[i].atom_count = g->num_atoms;
        mapped_meta[i].bond_offset = 0;
        mapped_meta[i].result = 0.0f;

        // 2. Flatten Atom Types (Thread-Safe: ranges disjuntos de mapped_atoms)
        // Potencialmente vectorizado pelo compilador com -O3 -march=native
        SmilesAtom* atoms = g->atoms;
        int num_atoms = g->num_atoms;

        for (int j = 0; j < num_atoms; j++) {
            mapped_atoms[base_offset + j] = (int)atoms[j].type;
        }
    }

    // PHASE 3: Atualizar global offset e calcular total de átomos
    SmilesGraph* last_graph = graphs[count - 1];
    int last_atoms = last_graph ? last_graph->num_atoms : 0;
    int final_offset = atom_offsets[count - 1] + last_atoms;

    // Calcular total de átomos processados
    int total_atoms_batch = final_offset - *global_atom_idx;

    *global_atom_idx = final_offset;

    free(atom_offsets);
    return total_atoms_batch;
}
