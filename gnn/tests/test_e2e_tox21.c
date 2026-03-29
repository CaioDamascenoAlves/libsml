/**
 * End-to-End Tox21 Inference Test
 *
 * Pipeline: SMILES -> Parse (CSR) -> Message Pass (GPU) -> Ternary Inference (CPU) -> Score
 *
 * Uses exported tox21_ternary.h weights from numpy training.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "../../include/smiles.h"
#include "../../vme/include/vme_connectivity.h"
#include "../../vme/include/vme_swar_parser.h"
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_gnn.h"
#include "../include/bitnet.h"
#include "../weights/tox21_ternary.h"

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT_TRUE(cond, msg) do { \
    tests_total++; \
    if (cond) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s\n", msg); } \
} while(0)

/**
 * @brief CPU-side ternary inference (Layer 2: readout)
 *
 * Takes aggregated node features from GPU message passing,
 * applies mean pooling, then ternary matmul with W2.
 *
 * @param messages GPU output (total_atoms * feat_dim floats)
 * @param total_atoms Number of atoms
 * @param feat_dim Feature dimension
 * @return Toxicity probability [0, 1]
 */
static float ternary_readout(const float* messages, int total_atoms, int feat_dim) {
    /* Mean pooling: average over all atoms */
    float pooled[64]; /* max feat_dim */
    memset(pooled, 0, feat_dim * sizeof(float));
    for (int i = 0; i < total_atoms; i++) {
        for (int f = 0; f < feat_dim; f++) {
            pooled[f] += messages[i * feat_dim + f];
        }
    }
    for (int f = 0; f < feat_dim; f++) {
        pooled[f] /= total_atoms;
    }

    /* Quantize pooled features to {-1, 0, +1} for ternary matmul */
    int8_t pooled_q[64];
    for (int f = 0; f < feat_dim; f++) {
        if (pooled[f] > 0.3f) pooled_q[f] = 1;
        else if (pooled[f] < -0.3f) pooled_q[f] = -1;
        else pooled_q[f] = 0;
    }

    /* Ternary dot product: W2 @ pooled_q + b2 */
    int32_t dot = bitnet_dot_scalar(tox21_w2, pooled_q, TOX21_HIDDEN_DIM);
    float logit = (float)dot + tox21_b2;

    /* Sigmoid */
    if (logit > 15.0f) return 1.0f;
    if (logit < -15.0f) return 0.0f;
    return 1.0f / (1.0f + expf(-logit));
}

/**
 * @brief Run full pipeline on a single SMILES string
 */
static float predict_toxicity(const char* smiles, VmeGNNContext* gnn_ctx,
                               VmeEngine* engine) {
    /* Step 1: Parse SMILES to CSR */
    int max_atoms = 256, max_edges = 512;
    int32_t atoms[256];
    uint32_t row_ptr[257], col_idx[512];
    uint8_t bond_types[512];
    VmeMoleculeMeta meta = {0};

    char buf[1024];
    snprintf(buf, sizeof(buf), "%s\n", smiles);
    const char* ret = vme_swar_extract_bonds(buf, atoms, row_ptr, col_idx,
                                              bond_types, &meta, 0, 0,
                                              max_atoms, max_edges);
    if (!ret && meta.atom_count == 0) return -1.0f;

    int n = meta.atom_count;

    /* Step 2: Upload to GPU and run message passing */
    VmeBuffer* buf_atoms = vme_buffer_create(engine, n * sizeof(int32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_row_ptr = vme_buffer_create(engine, (n + 1) * sizeof(uint32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_col_idx = vme_buffer_create(engine,
        (row_ptr[n] > 0 ? row_ptr[n] : 1) * sizeof(uint32_t),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_output = vme_buffer_create(engine,
        n * TOX21_HIDDEN_DIM * sizeof(float),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    void* mapped;
    mapped = vme_buffer_map(buf_atoms);
    memcpy(mapped, atoms, n * sizeof(int32_t));
    mapped = vme_buffer_map(buf_row_ptr);
    memcpy(mapped, row_ptr, (n + 1) * sizeof(uint32_t));
    mapped = vme_buffer_map(buf_col_idx);
    if (row_ptr[n] > 0) memcpy(mapped, col_idx, row_ptr[n] * sizeof(uint32_t));

    vme_gnn_message_pass(gnn_ctx, buf_atoms, buf_row_ptr, buf_col_idx, n, buf_output);

    /* Step 3: Read messages and do CPU readout */
    float* messages = (float*)vme_buffer_map(buf_output);
    float score = ternary_readout(messages, n, TOX21_HIDDEN_DIM);

    /* Cleanup */
    vme_buffer_destroy(engine, buf_atoms);
    vme_buffer_destroy(engine, buf_row_ptr);
    vme_buffer_destroy(engine, buf_col_idx);
    vme_buffer_destroy(engine, buf_output);

    return score;
}

int main() {
    printf("========================================\n");
    printf("  End-to-End Tox21 Inference Test\n");
    printf("  Target: %s\n", TOX21_TARGET);
    printf("========================================\n\n");

    /* Initialize Vulkan */
    VmeEngine* engine = vme_init();
    if (!engine) {
        printf("  [SKIP] Vulkan not available\n");
        return 0;
    }

    /* Initialize GNN with exported weights */
    /* Unpack W1 to float embedding for GPU shader */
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
    if (!gnn_ctx) {
        printf("  [FAIL] GNN init failed\n");
        vme_destroy(engine);
        return 1;
    }

    /* Test molecules */
    printf("--- Known Molecules ---\n");

    /* Benzene (generally non-toxic at low doses) */
    float score = predict_toxicity("c1ccccc1", gnn_ctx, engine);
    printf("  Benzene:      score = %.3f\n", score);
    ASSERT_TRUE(score >= 0.0f && score <= 1.0f, "Benzene score in [0,1]");

    /* Ethanol (generally low toxicity) */
    score = predict_toxicity("CCO", gnn_ctx, engine);
    printf("  Ethanol:      score = %.3f\n", score);
    ASSERT_TRUE(score >= 0.0f && score <= 1.0f, "Ethanol score in [0,1]");

    /* Aspirin */
    score = predict_toxicity("CC(=O)Oc1ccccc1C(=O)O", gnn_ctx, engine);
    printf("  Aspirin:      score = %.3f\n", score);
    ASSERT_TRUE(score >= 0.0f && score <= 1.0f, "Aspirin score in [0,1]");

    /* Caffeine */
    score = predict_toxicity("Cn1c(=O)c2c(ncn2C)n(C)c1=O", gnn_ctx, engine);
    printf("  Caffeine:     score = %.3f\n", score);
    ASSERT_TRUE(score >= 0.0f && score <= 1.0f, "Caffeine score in [0,1]");

    /* Pipeline test: score should be deterministic */
    printf("\n--- Determinism Test ---\n");
    float s1 = predict_toxicity("c1ccccc1", gnn_ctx, engine);
    float s2 = predict_toxicity("c1ccccc1", gnn_ctx, engine);
    ASSERT_TRUE(fabsf(s1 - s2) < 0.001f, "Same input -> same output");

    /* Cleanup */
    vme_gnn_destroy(gnn_ctx);
    vme_destroy(engine);

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");
    return tests_passed == tests_total ? 0 : 1;
}
