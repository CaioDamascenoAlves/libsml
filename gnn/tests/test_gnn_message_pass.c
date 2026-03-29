#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_gnn.h"

static int tests_passed = 0, tests_total = 0;

#define ASSERT_FLOAT(a, b, msg) do { \
    tests_total++; \
    if (fabs((a) - (b)) < 0.001f) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s: got %.3f, expected %.3f\n", msg, (double)(a), (double)(b)); } \
} while(0)

int main(void) {
    printf("========================================\n");
    printf("  GNN Message Passing Test\n");
    printf("========================================\n\n");

    VmeEngine* engine = vme_init();
    if (!engine) {
        printf("  [SKIP] Vulkan not available\n");
        return 0;
    }

    const uint32_t NUM_TYPES = 32;
    const uint32_t FEAT_DIM = 2;
    float embed_weights[32 * 2];
    memset(embed_weights, 0, sizeof(embed_weights));
    /* Carbon (type 1): embedding = [1.0, 2.0] */
    embed_weights[1 * 2 + 0] = 1.0f;
    embed_weights[1 * 2 + 1] = 2.0f;

    VmeGNNContext* ctx = vme_gnn_init(engine, embed_weights, NUM_TYPES, FEAT_DIM);
    if (!ctx) {
        printf("  [FAIL] GNN init failed\n");
        vme_destroy(engine);
        return 1;
    }

    /* Ethane CC: 2 carbon atoms, 1 bidirectional bond */
    int32_t atoms[2] = {1, 1};
    uint32_t row_ptr[3] = {0, 1, 2};
    uint32_t col_idx[2] = {1, 0};

    VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkMemoryPropertyFlags props = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
                                | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    VmeBuffer* buf_atoms   = vme_buffer_create(engine, 2 * sizeof(int32_t), usage, props);
    VmeBuffer* buf_row_ptr = vme_buffer_create(engine, 3 * sizeof(uint32_t), usage, props);
    VmeBuffer* buf_col_idx = vme_buffer_create(engine, 2 * sizeof(uint32_t), usage, props);
    VmeBuffer* buf_output  = vme_buffer_create(engine, 2 * FEAT_DIM * sizeof(float), usage, props);

    memcpy(vme_buffer_map(buf_atoms),   atoms,   sizeof(atoms));
    memcpy(vme_buffer_map(buf_row_ptr), row_ptr, sizeof(row_ptr));
    memcpy(vme_buffer_map(buf_col_idx), col_idx, sizeof(col_idx));
    vme_buffer_map(buf_output); /* ensure mapped for reading later */

    printf("--- Ethane CC (2 atoms, 1 bond) ---\n");
    vme_gnn_message_pass(ctx, buf_atoms, buf_row_ptr, buf_col_idx, 2, buf_output);

    float* msg = (float*)vme_buffer_map(buf_output);
    ASSERT_FLOAT(msg[0], 2.0f, "atom 0, feat 0 = 1+1 = 2.0");
    ASSERT_FLOAT(msg[1], 4.0f, "atom 0, feat 1 = 2+2 = 4.0");
    ASSERT_FLOAT(msg[2], 2.0f, "atom 1, feat 0 = 1+1 = 2.0");
    ASSERT_FLOAT(msg[3], 4.0f, "atom 1, feat 1 = 2+2 = 4.0");

    vme_buffer_destroy(engine, buf_atoms);
    vme_buffer_destroy(engine, buf_row_ptr);
    vme_buffer_destroy(engine, buf_col_idx);
    vme_buffer_destroy(engine, buf_output);
    vme_gnn_destroy(ctx);
    vme_destroy(engine);

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");
    return tests_passed == tests_total ? 0 : 1;
}
