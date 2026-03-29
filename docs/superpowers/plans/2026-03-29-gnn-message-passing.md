# GNN Message Passing Shader Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement a Vulkan compute shader that performs GNN message passing (neighbor feature aggregation) over CSR molecular graphs, with host-side dispatch code and correctness tests.

**Architecture:** One compute thread per atom. Each thread reads its neighbor list from CSR row_ptr/col_idx, aggregates neighbor atom type features via a learned weight lookup, and writes the aggregated message. Host code creates GPU buffers for CSR data, dispatches the shader, and reads results back.

**Tech Stack:** Vulkan compute (GLSL 450), SPIR-V (glslc), C99, existing VME infrastructure (vme_core.h)

---

## File Structure

| File | Role | Action |
|------|------|--------|
| `vme/shaders/gnn_message_pass.comp` | GLSL compute shader for neighbor aggregation | Create |
| `vme/shaders/gnn_message_pass.spv` | Compiled SPIR-V bytecode | Create (compiled) |
| `vme/include/vme_gnn.h` | Host-side GNN dispatch API | Create |
| `vme/src/vme_gnn.c` | Host-side implementation | Create |
| `gnn/tests/test_gnn_message_pass.c` | Correctness test with known molecule | Create |
| `gnn/tests/Makefile` | Add test target | Modify |

---

### Task 1: Compute Shader

**Files:**
- Create: `vme/shaders/gnn_message_pass.comp`
- Create: `vme/shaders/gnn_message_pass.spv`

- [ ] **Step 1: Write the GLSL compute shader**

Create `vme/shaders/gnn_message_pass.comp`:

```glsl
#version 450
layout(local_size_x = 64) in;

// Binding 0: Atom types (flattened int array, indexed globally)
layout(std430, set = 0, binding = 0) readonly buffer AtomTypes {
    int types[];
} atomTypes;

// Binding 1: CSR row pointers (size: total_atoms + 1)
layout(std430, set = 0, binding = 1) readonly buffer RowPtr {
    uint row_ptr[];
} csr;

// Binding 2: CSR column indices (size: total_directed_edges)
layout(std430, set = 0, binding = 2) readonly buffer ColIdx {
    uint col_idx[];
} edges;

// Binding 3: Feature embedding weights (atom_type -> feature vector)
// Layout: weights[atom_type * FEAT_DIM + feat_idx]
layout(std430, set = 0, binding = 3) readonly buffer Weights {
    float weights[];
} embedWeights;

// Binding 4: Output aggregated messages (total_atoms * FEAT_DIM floats)
layout(std430, set = 0, binding = 4) writeonly buffer Messages {
    float msg[];
} output;

// Push constant for dimensions
layout(push_constant) uniform Params {
    uint total_atoms;
    uint feat_dim;
} params;

void main() {
    uint atomIdx = gl_GlobalInvocationID.x;
    if (atomIdx >= params.total_atoms) return;

    uint edge_start = csr.row_ptr[atomIdx];
    uint edge_end = csr.row_ptr[atomIdx + 1];
    uint fd = params.feat_dim;

    // Aggregate neighbor features: sum of embedding(neighbor_type)
    // Initialize output to self-feature (self-loop)
    int self_type = atomTypes.types[atomIdx];
    uint out_base = atomIdx * fd;

    for (uint f = 0; f < fd; f++) {
        float sum = embedWeights.weights[self_type * fd + f]; // self-loop
        for (uint e = edge_start; e < edge_end; e++) {
            uint neighbor = edges.col_idx[e];
            int ntype = atomTypes.types[neighbor];
            sum += embedWeights.weights[ntype * fd + f];
        }
        output.msg[out_base + f] = sum;
    }
}
```

- [ ] **Step 2: Compile to SPIR-V**

Run: `cd /home/caio/Desktop/libsml/vme/shaders && glslc gnn_message_pass.comp -o gnn_message_pass.spv`
Expected: No errors. SPV file created.

- [ ] **Step 3: Commit**

```bash
git add vme/shaders/gnn_message_pass.comp vme/shaders/gnn_message_pass.spv
git commit -m "feat(gnn): add message passing compute shader (Vulkan GLSL)"
```

---

### Task 2: Host-Side Dispatch Code

**Files:**
- Create: `vme/include/vme_gnn.h`
- Create: `vme/src/vme_gnn.c`

- [ ] **Step 1: Create vme_gnn.h**

```c
#ifndef VME_GNN_H
#define VME_GNN_H

#include "vme_core.h"
#include <stdint.h>
#include <stddef.h>

/**
 * @brief GNN message passing context
 *
 * Manages Vulkan resources for running GNN message passing on GPU.
 * Shader performs neighbor feature aggregation over CSR molecular graphs.
 */
typedef struct {
    VmeEngine* engine;
    VmeShader* shader;
    VmeBuffer* buf_weights;  /* embedding weights, persistent */
    uint32_t feat_dim;
} VmeGNNContext;

/**
 * @brief Initialize GNN message passing context
 * @param engine Initialized VME engine
 * @param embed_weights Embedding weight table (num_atom_types * feat_dim floats)
 * @param num_atom_types Number of distinct atom types (e.g. 32)
 * @param feat_dim Feature dimension per atom (e.g. 8, 16, 32)
 * @return Context or NULL on failure
 */
VmeGNNContext* vme_gnn_init(VmeEngine* engine,
                            const float* embed_weights,
                            uint32_t num_atom_types,
                            uint32_t feat_dim);

/**
 * @brief Run message passing on a batch of atoms
 * @param ctx GNN context
 * @param buf_atoms Buffer with atom types (int32, flattened)
 * @param buf_row_ptr Buffer with CSR row pointers (uint32)
 * @param buf_col_idx Buffer with CSR column indices (uint32)
 * @param total_atoms Total number of atoms across all molecules
 * @param buf_output Pre-allocated output buffer (total_atoms * feat_dim floats)
 */
void vme_gnn_message_pass(VmeGNNContext* ctx,
                          VmeBuffer* buf_atoms,
                          VmeBuffer* buf_row_ptr,
                          VmeBuffer* buf_col_idx,
                          uint32_t total_atoms,
                          VmeBuffer* buf_output);

/**
 * @brief Free GNN context and associated GPU resources
 */
void vme_gnn_destroy(VmeGNNContext* ctx);

#endif /* VME_GNN_H */
```

- [ ] **Step 2: Implement vme_gnn.c**

```c
#include "../include/vme_gnn.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t* load_spv(const char* path, size_t* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t* buf = (uint32_t*)malloc(len);
    if (fread(buf, 1, len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)len;
    return buf;
}

VmeGNNContext* vme_gnn_init(VmeEngine* engine,
                            const float* embed_weights,
                            uint32_t num_atom_types,
                            uint32_t feat_dim) {
    VmeGNNContext* ctx = (VmeGNNContext*)calloc(1, sizeof(VmeGNNContext));
    if (!ctx) return NULL;

    ctx->engine = engine;
    ctx->feat_dim = feat_dim;

    /* Load shader */
    size_t spv_size;
    uint32_t* spv = load_spv("vme/shaders/gnn_message_pass.spv", &spv_size);
    if (!spv) {
        /* Try relative to executable */
        spv = load_spv("../../vme/shaders/gnn_message_pass.spv", &spv_size);
    }
    if (!spv) {
        fprintf(stderr, "[GNN] Failed to load gnn_message_pass.spv\n");
        free(ctx);
        return NULL;
    }
    ctx->shader = vme_shader_create(engine, spv, spv_size, 5);
    free(spv);
    if (!ctx->shader) {
        free(ctx);
        return NULL;
    }

    /* Upload embedding weights */
    size_t weight_bytes = num_atom_types * feat_dim * sizeof(float);
    ctx->buf_weights = vme_buffer_create(engine, weight_bytes);
    if (ctx->buf_weights && ctx->buf_weights->mapped) {
        memcpy(ctx->buf_weights->mapped, embed_weights, weight_bytes);
    }

    return ctx;
}

void vme_gnn_message_pass(VmeGNNContext* ctx,
                          VmeBuffer* buf_atoms,
                          VmeBuffer* buf_row_ptr,
                          VmeBuffer* buf_col_idx,
                          uint32_t total_atoms,
                          VmeBuffer* buf_output) {
    VmeBuffer* buffers[5] = {
        buf_atoms,      /* binding 0: atom types */
        buf_row_ptr,    /* binding 1: CSR row pointers */
        buf_col_idx,    /* binding 2: CSR column indices */
        ctx->buf_weights, /* binding 3: embedding weights */
        buf_output      /* binding 4: output messages */
    };

    uint32_t groups_x = (total_atoms + 63) / 64;
    vme_compute_run(ctx->engine, ctx->shader, buffers, 5, groups_x, 1, 1);
}

void vme_gnn_destroy(VmeGNNContext* ctx) {
    if (!ctx) return;
    if (ctx->buf_weights) vme_buffer_destroy(ctx->buf_weights);
    if (ctx->shader) vme_shader_destroy(ctx->engine, ctx->shader);
    free(ctx);
}
```

- [ ] **Step 3: Commit**

```bash
git add vme/include/vme_gnn.h vme/src/vme_gnn.c
git commit -m "feat(gnn): add host-side GNN message passing dispatch"
```

---

### Task 3: Correctness Test

**Files:**
- Create: `gnn/tests/test_gnn_message_pass.c`
- Modify: `gnn/tests/Makefile`

- [ ] **Step 1: Create test with known molecule**

Create `gnn/tests/test_gnn_message_pass.c`:

```c
/**
 * Test GNN message passing on a simple known molecule: ethane (CC)
 *
 * Graph: C0 -- C1 (single bond, bidirectional)
 * CSR: row_ptr = [0, 1, 2], col_idx = [1, 0]
 * Atom types: [SMILES_ATOM_C, SMILES_ATOM_C] = [1, 1]
 *
 * With feat_dim=2 and embedding weights:
 *   type 0: [0.0, 0.0]  (unused)
 *   type 1: [1.0, 2.0]  (Carbon)
 *
 * Message pass with self-loop:
 *   atom 0: self(C) + neighbor(C) = [1+1, 2+2] = [2.0, 4.0]
 *   atom 1: self(C) + neighbor(C) = [1+1, 2+2] = [2.0, 4.0]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_gnn.h"

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT_FLOAT(a, b, msg) do { \
    tests_total++; \
    if (fabs((a) - (b)) < 0.001f) { printf("  [OK] %s\n", msg); tests_passed++; } \
    else { printf("  [FAIL] %s: got %.3f, expected %.3f\n", msg, (double)(a), (double)(b)); } \
} while(0)

int main() {
    printf("========================================\n");
    printf("  GNN Message Passing Test\n");
    printf("========================================\n\n");

    /* Initialize Vulkan */
    VmeEngine* engine = vme_init();
    if (!engine) {
        printf("  [SKIP] Vulkan not available\n");
        return 0;
    }

    /* Setup embedding weights: 32 atom types x 2 features */
    const uint32_t NUM_TYPES = 32;
    const uint32_t FEAT_DIM = 2;
    float embed_weights[32 * 2];
    memset(embed_weights, 0, sizeof(embed_weights));
    embed_weights[1 * 2 + 0] = 1.0f;  /* Carbon type=1, feat[0] */
    embed_weights[1 * 2 + 1] = 2.0f;  /* Carbon type=1, feat[1] */

    VmeGNNContext* ctx = vme_gnn_init(engine, embed_weights, NUM_TYPES, FEAT_DIM);
    if (!ctx) {
        printf("  [FAIL] GNN context init failed\n");
        vme_destroy(engine);
        return 1;
    }

    /* Ethane: 2 atoms, 2 directed edges */
    int32_t atoms[2] = {1, 1};  /* Both carbon */
    uint32_t row_ptr[3] = {0, 1, 2};
    uint32_t col_idx[2] = {1, 0};  /* bidirectional */

    /* Create GPU buffers */
    VmeBuffer* buf_atoms = vme_buffer_create(engine, 2 * sizeof(int32_t));
    VmeBuffer* buf_row_ptr = vme_buffer_create(engine, 3 * sizeof(uint32_t));
    VmeBuffer* buf_col_idx = vme_buffer_create(engine, 2 * sizeof(uint32_t));
    VmeBuffer* buf_output = vme_buffer_create(engine, 2 * FEAT_DIM * sizeof(float));

    /* Upload data */
    memcpy(buf_atoms->mapped, atoms, sizeof(atoms));
    memcpy(buf_row_ptr->mapped, row_ptr, sizeof(row_ptr));
    memcpy(buf_col_idx->mapped, col_idx, sizeof(col_idx));

    /* Run message passing */
    printf("--- Ethane CC (2 atoms, 1 bond) ---\n");
    vme_gnn_message_pass(ctx, buf_atoms, buf_row_ptr, buf_col_idx, 2, buf_output);

    /* Read results */
    float* msg = (float*)buf_output->mapped;
    ASSERT_FLOAT(msg[0], 2.0f, "atom 0, feat 0 = 1+1 = 2.0");
    ASSERT_FLOAT(msg[1], 4.0f, "atom 0, feat 1 = 2+2 = 4.0");
    ASSERT_FLOAT(msg[2], 2.0f, "atom 1, feat 0 = 1+1 = 2.0");
    ASSERT_FLOAT(msg[3], 4.0f, "atom 1, feat 1 = 2+2 = 4.0");

    /* Cleanup */
    vme_buffer_destroy(buf_atoms);
    vme_buffer_destroy(buf_row_ptr);
    vme_buffer_destroy(buf_col_idx);
    vme_buffer_destroy(buf_output);
    vme_gnn_destroy(ctx);
    vme_destroy(engine);

    printf("\n========================================\n");
    printf("  Results: %d/%d tests passed\n", tests_passed, tests_total);
    printf("========================================\n");
    return tests_passed == tests_total ? 0 : 1;
}
```

- [ ] **Step 2: Add Makefile target**

Add to `gnn/tests/Makefile`:

```makefile
VME_SRC = ../../vme/src/vme_core.c ../../vme/src/vme_gnn.c
VME_INCLUDES = -I../../vme/include
VULKAN_FLAGS = -lvulkan

test_gnn_message_pass: test_gnn_message_pass.c $(VME_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o test_gnn_message_pass test_gnn_message_pass.c $(VME_SRC) $(LDFLAGS) $(VULKAN_FLAGS)
```

Add `test_gnn_message_pass` to `all:` and `clean:`.

- [ ] **Step 3: Build and run**

Run: `cd gnn/tests && make test_gnn_message_pass && ./test_gnn_message_pass`
Expected: 4/4 tests pass (or SKIP if no Vulkan)

- [ ] **Step 4: Commit**

```bash
git add gnn/tests/test_gnn_message_pass.c gnn/tests/Makefile
git commit -m "test(gnn): add message passing correctness test (ethane)"
```
