/**
 * VME Parser: Integration with smiles.h
 *
 * Strategy: Reuse the complete, battle-tested parser from smiles.h
 * and extract data into VME-compatible buffers.
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "../include/vme_parser.h"
#include <string.h>
#include <stdlib.h>

const char* vme_parse_with_connectivity(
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
) {
    // Find end of current line (molecule)
    const char* line_end = input;
    while (*line_end != '\0' && *line_end != '\n' && *line_end != '\r') {
        line_end++;
    }

    // Empty line or invalid
    if (line_end == input) {
        if (*line_end == '\0') return NULL; // EOF
        return line_end + 1; // Skip empty line
    }

    // Extract SMILES string (null-terminate temporarily)
    size_t smiles_len = line_end - input;
    char* smiles_copy = (char*)malloc(smiles_len + 1);
    if (!smiles_copy) return NULL;

    memcpy(smiles_copy, input, smiles_len);
    smiles_copy[smiles_len] = '\0';

    // Parse using smiles.h (complete parser, all features)
    SmilesGraph* graph = smiles_parse(smiles_copy);
    free(smiles_copy);

    if (!graph) {
        // Parse error: skip this molecule
        meta->atom_count = 0;
        meta->bond_offset = base_edge_offset;
        meta->atom_offset = base_atom_offset;
        return (*line_end == '\0') ? NULL : (line_end + 1);
    }

    // Check capacity
    if (base_atom_offset + graph->num_atoms > max_atoms ||
        base_edge_offset + graph->num_edges > max_edges) {
        smiles_graph_free(graph);
        return NULL; // Buffer overflow
    }

    // Extract atom types
    for (int i = 0; i < graph->num_atoms; i++) {
        out_atoms[base_atom_offset + i] = graph->atoms[i].type;
    }

    // Extract CSR structure (TRANSFORM TO GLOBAL INDEXING)
    // row_ptr: cada entrada recebe base_edge_offset
    for (int i = 0; i <= graph->num_atoms; i++) {
        out_row_ptr[i] = graph->row_ptr[i] + base_edge_offset;
    }

    // col_idx: cada entrada recebe base_atom_offset
    for (int i = 0; i < graph->num_edges; i++) {
        out_col_idx[base_edge_offset + i] = graph->col_indices[i] + base_atom_offset;
        out_bond_types[base_edge_offset + i] = graph->bond_types[i];
    }

    // Fill metadata
    meta->atom_offset = base_atom_offset;
    meta->bond_offset = base_edge_offset;
    meta->atom_count = graph->num_atoms;
    meta->result = 0.0f; // Unused for now

    // Cleanup
    smiles_graph_free(graph);

    // Return pointer to next molecule
    if (*line_end == '\0') return NULL; // EOF
    if (*line_end == '\r' && *(line_end + 1) == '\n') return line_end + 2; // CRLF
    return line_end + 1; // LF
}
