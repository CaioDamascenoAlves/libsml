/**
 * End-to-End Tox21 Inference Benchmark
 *
 * Measures throughput of full pipeline on ChEMBL dataset:
 * SMILES -> Parse (CSR) -> GPU Message Pass -> CPU Ternary Readout -> Score
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "../../vme/include/vme_connectivity.h"
#include "../../vme/include/vme_swar_parser.h"
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_gnn.h"
#include "../include/bitnet.h"
#include "../weights/tox21_ternary.h"

static inline double get_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

/* Batch processing: parse multiple molecules, batch GPU dispatch */
#define MAX_BATCH_ATOMS  65536
#define MAX_BATCH_EDGES  131072
#define MAX_BATCH_MOLS   4096

typedef struct {
    int32_t atoms[MAX_BATCH_ATOMS];
    uint32_t row_ptr[MAX_BATCH_ATOMS + 1];
    uint32_t col_idx[MAX_BATCH_EDGES];
    int mol_atom_offset[MAX_BATCH_MOLS];
    int mol_atom_count[MAX_BATCH_MOLS];
    int total_atoms;
    int total_edges;
    int mol_count;
} Batch;

static void batch_init(Batch* b) {
    b->total_atoms = 0;
    b->total_edges = 0;
    b->mol_count = 0;
    b->row_ptr[0] = 0;
}

static int batch_add(Batch* b, const char* smiles) {
    int32_t atoms[256];
    uint32_t rp[257], ci[512];
    uint8_t bt[512];
    VmeMoleculeMeta meta = {0};

    char buf[1024];
    int len = snprintf(buf, sizeof(buf), "%s\n", smiles);
    if (len <= 1) return 0;

    vme_swar_extract_bonds(buf, atoms, rp, ci, bt, &meta, 0, 0, 256, 512);
    int n = meta.atom_count;
    if (n == 0 || n > 200) return 0;

    int ne = rp[n]; /* total directed edges */
    if (b->total_atoms + n > MAX_BATCH_ATOMS ||
        b->total_edges + ne > MAX_BATCH_EDGES ||
        b->mol_count >= MAX_BATCH_MOLS) return -1; /* batch full */

    /* Copy atoms */
    int aoff = b->total_atoms;
    memcpy(b->atoms + aoff, atoms, n * sizeof(int32_t));

    /* Copy CSR with offset adjustment */
    for (int i = 0; i <= n; i++) {
        b->row_ptr[aoff + i] = rp[i] + b->total_edges;
    }
    memcpy(b->col_idx + b->total_edges, ci, ne * sizeof(uint32_t));
    /* Adjust col_idx to global atom indices */
    for (int i = 0; i < ne; i++) {
        b->col_idx[b->total_edges + i] += aoff;
    }

    b->mol_atom_offset[b->mol_count] = aoff;
    b->mol_atom_count[b->mol_count] = n;
    b->mol_count++;
    b->total_atoms += n;
    b->total_edges += ne;
    return 1;
}

static float ternary_readout_single(const float* messages, int offset,
                                     int n, int feat_dim) {
    float pooled[64];
    memset(pooled, 0, feat_dim * sizeof(float));
    for (int i = 0; i < n; i++) {
        for (int f = 0; f < feat_dim; f++) {
            pooled[f] += messages[(offset + i) * feat_dim + f];
        }
    }
    for (int f = 0; f < feat_dim; f++) pooled[f] /= n;

    int8_t pq[64];
    for (int f = 0; f < feat_dim; f++) {
        if (pooled[f] > 0.3f) pq[f] = 1;
        else if (pooled[f] < -0.3f) pq[f] = -1;
        else pq[f] = 0;
    }

    int32_t dot = bitnet_dot_scalar(tox21_w2, pq, TOX21_HIDDEN_DIM);
    float logit = (float)dot + tox21_b2;
    if (logit > 15.0f) return 1.0f;
    if (logit < -15.0f) return 0.0f;
    return 1.0f / (1.0f + expf(-logit));
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <smiles_file>\n", argv[0]);
        return 1;
    }

    printf("========================================\n");
    printf("  E2E Tox21 Inference Benchmark\n");
    printf("========================================\n\n");

    /* Initialize Vulkan */
    VmeEngine* engine = vme_init();
    if (!engine) {
        printf("Vulkan not available\n");
        return 1;
    }

    /* Unpack W1 for GPU embedding */
    float embed_weights[TOX21_NUM_ATOM_TYPES * TOX21_HIDDEN_DIM];
    memset(embed_weights, 0, sizeof(embed_weights));
    for (int t = 0; t < TOX21_NUM_ATOM_TYPES; t++) {
        int8_t unpacked[16];
        bitnet_unpack16(tox21_w1[t][0], unpacked);
        for (int f = 0; f < TOX21_HIDDEN_DIM; f++) {
            embed_weights[t * TOX21_HIDDEN_DIM + f] = (float)unpacked[f];
        }
    }

    VmeGNNContext* gnn_ctx = vme_gnn_init(engine, embed_weights,
                                           TOX21_NUM_ATOM_TYPES, TOX21_HIDDEN_DIM);
    if (!gnn_ctx) { printf("GNN init failed\n"); return 1; }

    /* Pre-allocate GPU buffers for batch */
    VmeBuffer* buf_atoms = vme_buffer_create(engine,
        MAX_BATCH_ATOMS * sizeof(int32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_row_ptr = vme_buffer_create(engine,
        (MAX_BATCH_ATOMS + 1) * sizeof(uint32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_col_idx = vme_buffer_create(engine,
        MAX_BATCH_EDGES * sizeof(uint32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_output = vme_buffer_create(engine,
        MAX_BATCH_ATOMS * TOX21_HIDDEN_DIM * sizeof(float),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    /* Read SMILES file */
    FILE* f = fopen(argv[1], "r");
    if (!f) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }

    char line[4096];
    long total_mols = 0, total_predicted = 0;
    int batches = 0;
    Batch batch;
    batch_init(&batch);

    double start = get_time_ms();

    while (fgets(line, sizeof(line), f)) {
        /* Strip newline */
        int len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        if (len == 0) continue;
        total_mols++;

        int rc = batch_add(&batch, line);
        if (rc == -1) {
            /* Batch full: dispatch to GPU */
            void* mapped;
            mapped = vme_buffer_map(buf_atoms);
            memcpy(mapped, batch.atoms, batch.total_atoms * sizeof(int32_t));
            mapped = vme_buffer_map(buf_row_ptr);
            memcpy(mapped, batch.row_ptr, (batch.total_atoms + 1) * sizeof(uint32_t));
            mapped = vme_buffer_map(buf_col_idx);
            memcpy(mapped, batch.col_idx, batch.total_edges * sizeof(uint32_t));

            vme_gnn_message_pass(gnn_ctx, buf_atoms, buf_row_ptr, buf_col_idx,
                                  batch.total_atoms, buf_output);

            float* messages = (float*)vme_buffer_map(buf_output);
            for (int m = 0; m < batch.mol_count; m++) {
                ternary_readout_single(messages, batch.mol_atom_offset[m],
                                        batch.mol_atom_count[m], TOX21_HIDDEN_DIM);
            }
            total_predicted += batch.mol_count;
            batches++;

            /* Reset batch and retry current molecule */
            batch_init(&batch);
            batch_add(&batch, line);
        }
        /* rc == 0: parse failed, skip */
    }

    /* Final batch */
    if (batch.mol_count > 0) {
        void* mapped;
        mapped = vme_buffer_map(buf_atoms);
        memcpy(mapped, batch.atoms, batch.total_atoms * sizeof(int32_t));
        mapped = vme_buffer_map(buf_row_ptr);
        memcpy(mapped, batch.row_ptr, (batch.total_atoms + 1) * sizeof(uint32_t));
        mapped = vme_buffer_map(buf_col_idx);
        memcpy(mapped, batch.col_idx, batch.total_edges * sizeof(uint32_t));

        vme_gnn_message_pass(gnn_ctx, buf_atoms, buf_row_ptr, buf_col_idx,
                              batch.total_atoms, buf_output);

        float* messages = (float*)vme_buffer_map(buf_output);
        for (int m = 0; m < batch.mol_count; m++) {
            ternary_readout_single(messages, batch.mol_atom_offset[m],
                                    batch.mol_atom_count[m], TOX21_HIDDEN_DIM);
        }
        total_predicted += batch.mol_count;
        batches++;
    }

    double elapsed_ms = get_time_ms() - start;
    double seconds = elapsed_ms / 1000.0;
    fclose(f);

    printf("=== RESULTS ===\n");
    printf("Total SMILES:    %ld\n", total_mols);
    printf("Predicted:       %ld\n", total_predicted);
    printf("Batches:         %d\n", batches);
    printf("Time:            %.2f s\n", seconds);
    printf("Throughput:      %.0f mol/s\n", total_predicted / seconds);
    printf("                 %.2f K mol/s\n", total_predicted / seconds / 1000.0);

    /* Cleanup */
    vme_buffer_destroy(engine, buf_atoms);
    vme_buffer_destroy(engine, buf_row_ptr);
    vme_buffer_destroy(engine, buf_col_idx);
    vme_buffer_destroy(engine, buf_output);
    vme_gnn_destroy(gnn_ctx);
    vme_destroy(engine);

    return 0;
}
