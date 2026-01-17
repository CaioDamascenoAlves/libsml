#ifndef VME_CONNECTIVITY_H
#define VME_CONNECTIVITY_H

#include <stdint.h>
#include "vme_protocol.h"

/**
 * @brief Bit-packed Adjacency Matrix Entry (64-bit)
 * Represents connectivity for one atom (up to 64 neighbors? No, usually dense bitmask for small molecules).
 * For GNN, we typically need a CSR (Compressed Sparse Row) or Edge List.
 * 
 * However, for 1.58-bit GNN, we might use a custom format.
 * Let's stick to standard CSR for compatibility with the shader plan.
 * 
 * CSR Arrays:
 * - row_ptr: uint32_t[num_atoms + 1]
 * - col_idx: uint32_t[num_edges]
 */

/**
 * @brief Extract bonds from SMILES string using SWAR/SIMD techniques.
 * 
 * @param input Pointer to the start of SMILES string for the molecule.
 * @param length Length of the SMILES string.
 * @param atom_count Number of atoms (previously determined).
 * @param base_bond_offset Offset in the global bond buffer where we should start writing.
 * @param out_row_ptr Output buffer for CSR row pointers (size: atom_count + 1).
 * @param out_col_idx Output buffer for CSR column indices (global buffer).
 * @param max_edges Maximum number of edges allowed in out_col_idx.
 * @return int Number of edges extracted, or -1 on error.
 */
int vme_swar_extract_bonds(
    const char* input,
    size_t length,
    int atom_count,
    int base_bond_offset,
    uint32_t* out_row_ptr,
    uint32_t* out_col_idx,
    int max_edges
);

#endif // VME_CONNECTIVITY_H
