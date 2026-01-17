#ifndef VME_CONNECTIVITY_H
#define VME_CONNECTIVITY_H

#include <stdint.h>
#include "vme_protocol.h"

/**
 * @brief Extração de conectividade SWAR otimizada
 *
 * Processa a string SMILES para gerar a estrutura CSR diretamente,
 * usando classificação de caracteres SIMD e construção de grafo em passe único.
 *
 * @param input SMILES string
 * @param out_atoms Buffer para tipos de átomos
 * @param out_row_ptr Buffer para CSR row pointers
 * @param out_col_idx Buffer para CSR column indices
 * @param out_bond_types Buffer para bond types
 * @param meta Metadata (output)
 * @param base_atom_offset Offset global para atoms
 * @param base_edge_offset Offset global para edges
 * @param max_atoms Capacidade atoms
 * @param max_edges Capacidade edges
 *
 * @return Ponteiro para o próximo caractere após a molécula processada
 */
const char* vme_swar_extract_bonds(
    const char* restrict input,
    int32_t* restrict out_atoms,
    uint32_t* restrict out_row_ptr,
    uint32_t* restrict out_col_idx,
    uint8_t* restrict out_bond_types,
    VmeMoleculeMeta* restrict meta,
    int base_atom_offset,
    int base_edge_offset,
    int max_atoms,
    int max_edges
);

#endif // VME_CONNECTIVITY_H