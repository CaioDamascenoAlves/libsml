#include "../include/vme_gnn.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t* load_spv_file(const char* path, size_t* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t* buf = (uint32_t*)malloc((size_t)len);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)len;
    return buf;
}

VmeGNNContext* vme_gnn_init(VmeEngine* engine, const float* embed_weights,
                            uint32_t num_atom_types, uint32_t feat_dim) {
    if (!engine || !embed_weights || num_atom_types == 0 || feat_dim == 0) return NULL;

    /* Try multiple paths for the SPV file */
    const char* spv_paths[] = {
        "vme/shaders/gnn_message_pass.spv",
        "../vme/shaders/gnn_message_pass.spv",
        "../../vme/shaders/gnn_message_pass.spv",
        "../../../vme/shaders/gnn_message_pass.spv",
        "shaders/gnn_message_pass.spv",
        "../shaders/gnn_message_pass.spv",
        NULL
    };

    size_t spv_size = 0;
    uint32_t* spv_code = NULL;
    for (int i = 0; spv_paths[i] != NULL; i++) {
        spv_code = load_spv_file(spv_paths[i], &spv_size);
        if (spv_code) break;
    }
    if (!spv_code) {
        fprintf(stderr, "[GNN] Failed to load gnn_message_pass.spv\n");
        return NULL;
    }

    /* Create shader with 6 bindings:
     * 0: atoms, 1: row_ptr, 2: col_idx, 3: weights, 4: output, 5: params */
    VmeShader* shader = vme_shader_create(engine, spv_code, spv_size, 6);
    free(spv_code);
    if (!shader) {
        fprintf(stderr, "[GNN] Failed to create shader\n");
        return NULL;
    }

    /* Create persistent weight buffer */
    size_t weights_size = (size_t)num_atom_types * feat_dim * sizeof(float);
    VmeBuffer* buf_weights = vme_buffer_create(engine, weights_size,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (!buf_weights) {
        fprintf(stderr, "[GNN] Failed to create weight buffer\n");
        vme_shader_destroy(engine, shader);
        return NULL;
    }

    void* mapped_weights = vme_buffer_map(buf_weights);
    if (!mapped_weights) {
        fprintf(stderr, "[GNN] Failed to map weight buffer\n");
        vme_buffer_destroy(engine, buf_weights);
        vme_shader_destroy(engine, shader);
        return NULL;
    }
    memcpy(mapped_weights, embed_weights, weights_size);

    /* Create params buffer: [total_atoms, feat_dim] */
    VmeBuffer* buf_params = vme_buffer_create(engine, 2 * sizeof(uint32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (!buf_params) {
        fprintf(stderr, "[GNN] Failed to create params buffer\n");
        vme_buffer_destroy(engine, buf_weights);
        vme_shader_destroy(engine, shader);
        return NULL;
    }

    uint32_t* params = (uint32_t*)vme_buffer_map(buf_params);
    if (!params) {
        fprintf(stderr, "[GNN] Failed to map params buffer\n");
        vme_buffer_destroy(engine, buf_params);
        vme_buffer_destroy(engine, buf_weights);
        vme_shader_destroy(engine, shader);
        return NULL;
    }
    params[0] = 0;          /* total_atoms (set at dispatch time) */
    params[1] = feat_dim;

    /* Assemble context */
    VmeGNNContext* ctx = (VmeGNNContext*)calloc(1, sizeof(VmeGNNContext));
    if (!ctx) {
        vme_buffer_destroy(engine, buf_params);
        vme_buffer_destroy(engine, buf_weights);
        vme_shader_destroy(engine, shader);
        return NULL;
    }
    ctx->engine = engine;
    ctx->shader = shader;
    ctx->buf_weights = buf_weights;
    ctx->buf_params = buf_params;
    ctx->feat_dim = feat_dim;

    return ctx;
}

void vme_gnn_message_pass(VmeGNNContext* ctx, VmeBuffer* buf_atoms,
                          VmeBuffer* buf_row_ptr, VmeBuffer* buf_col_idx,
                          uint32_t total_atoms, VmeBuffer* buf_output) {
    if (!ctx || !buf_atoms || !buf_row_ptr || !buf_col_idx || !buf_output) return;

    /* Update params buffer with current total_atoms */
    uint32_t* params = (uint32_t*)vme_buffer_map(ctx->buf_params);
    params[0] = total_atoms;
    params[1] = ctx->feat_dim;

    /* Assemble 6 buffers in binding order */
    VmeBuffer* buffers[6] = {
        buf_atoms, buf_row_ptr, buf_col_idx,
        ctx->buf_weights, buf_output, ctx->buf_params
    };

    /* Dispatch with workgroup size 64 */
    uint32_t groups = (total_atoms + 63) / 64;
    vme_compute_run(ctx->engine, ctx->shader, buffers, 6, groups, 1, 1);
}

void vme_gnn_destroy(VmeGNNContext* ctx) {
    if (!ctx) return;
    if (ctx->buf_weights) vme_buffer_destroy(ctx->engine, ctx->buf_weights);
    if (ctx->buf_params) vme_buffer_destroy(ctx->engine, ctx->buf_params);
    if (ctx->shader) vme_shader_destroy(ctx->engine, ctx->shader);
    free(ctx);
}
