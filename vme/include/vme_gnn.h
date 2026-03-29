#ifndef VME_GNN_H
#define VME_GNN_H

#include "vme_core.h"
#include <stdint.h>
#include <stddef.h>

/**
 * @brief GNN message passing context
 */
typedef struct {
    VmeEngine* engine;
    VmeShader* shader;
    VmeBuffer* buf_weights;
    VmeBuffer* buf_params;
    uint32_t feat_dim;
} VmeGNNContext;

/**
 * @brief Initialize GNN message passing context
 * @param engine Initialized VME engine
 * @param embed_weights Embedding weight table (num_atom_types * feat_dim floats)
 * @param num_atom_types Number of distinct atom types
 * @param feat_dim Feature dimension per atom
 * @return Context or NULL on failure
 */
VmeGNNContext* vme_gnn_init(VmeEngine* engine,
                            const float* embed_weights,
                            uint32_t num_atom_types,
                            uint32_t feat_dim);

/**
 * @brief Run message passing on atoms with CSR adjacency
 * @param ctx GNN context
 * @param buf_atoms Buffer with atom types (int32)
 * @param buf_row_ptr CSR row pointers (uint32)
 * @param buf_col_idx CSR column indices (uint32)
 * @param total_atoms Number of atoms
 * @param buf_output Output buffer (total_atoms * feat_dim floats)
 */
void vme_gnn_message_pass(VmeGNNContext* ctx,
                          VmeBuffer* buf_atoms,
                          VmeBuffer* buf_row_ptr,
                          VmeBuffer* buf_col_idx,
                          uint32_t total_atoms,
                          VmeBuffer* buf_output);

/**
 * @brief Free GNN context
 */
void vme_gnn_destroy(VmeGNNContext* ctx);

#endif /* VME_GNN_H */
