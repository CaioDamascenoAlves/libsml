#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../include/vme_core.h"
#include "../include/vme_dispatch.h"
#include "../include/vme_swar_parser.h"
#include "../include/vme_connectivity.h"
#include "../../include/smiles.h"

// Helper to compare float
int is_close(float a, float b, float epsilon) {
    return fabs(a - b) < epsilon;
}

int main() {
    printf("=== VME Multi-Property Dispatch Test ===\n");

    // 1. Initialize Engine
    VmeEngine* engine = vme_init();
    if (!vme_is_ready(engine)) {
        printf("Skipping test: Vulkan not available.\n");
        return 0; // Not a failure, just skip
    }
    printf("[Init] Vulkan Engine Ready: %s\n", vme_get_gpu_name(engine));

    // 2. Initialize Property Context
    VmePropertyContext* prop_ctx = vme_prop_context_init(engine);
    if (!prop_ctx) {
        printf("[Error] Failed to init property context.\n");
        return 1;
    }
    printf("[Init] Property Context Ready.\n");

    // 3. Prepare Batch Data (Host Side)
    const char* molecules[] = {
        "CCO",          // Ethanol
        "c1ccccc1",     // Benzene
        "C(=O)O",       // Formic Acid
        "CC(=O)Oc1ccccc1C(=O)O" // Aspirin
    };
    int count = 4;

    // Allocate Host Buffers
    int max_atoms = 1024;
    int32_t* atoms = calloc(max_atoms, sizeof(int32_t));
    VmeMoleculeMeta* meta = calloc(count, sizeof(VmeMoleculeMeta));
    
    // Dummy buffers for connectivity (not used by property shader yet, but needed for parser)
    uint32_t* row_ptr = calloc(max_atoms + 1, sizeof(uint32_t));
    uint32_t* col_idx = calloc(max_atoms * 4, sizeof(uint32_t));
    uint8_t* bond_types = calloc(max_atoms * 4, sizeof(uint8_t));

    // Parse Molecules (SWAR)
    int current_atom_offset = 0;
    int current_edge_offset = 0;

    printf("[Parse] Parsing %d molecules via SWAR...\n", count);
    for (int i = 0; i < count; i++) {
        VmeMoleculeMeta m = {0};
        const char* next = vme_swar_extract_bonds(
            molecules[i],
            atoms, row_ptr, col_idx, bond_types, &m,
            current_atom_offset, current_edge_offset,
            max_atoms, max_atoms * 4
        );
        
        if (m.atom_count == 0) {
            printf("[Error] Parsing failed (no atoms) for: %s\n", molecules[i]);
            return 1;
        }
        // next can be NULL if EOF reached, which is expected for single strings

        meta[i] = m; // Copy metadata
        current_atom_offset += m.atom_count;
        current_edge_offset += 0; // Not tracking edges for this specific test
    }
    printf("[Parse] Total atoms: %d\n", current_atom_offset);

    // 4. Create GPU Buffers (Input)
    VmeBuffer* buf_atoms = vme_buffer_create(engine, max_atoms * sizeof(int32_t), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_meta  = vme_buffer_create(engine, count * sizeof(VmeMoleculeMeta), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    // Upload Data
    void* p_atoms = vme_buffer_map(buf_atoms);
    memcpy(p_atoms, atoms, max_atoms * sizeof(int32_t));
    vme_buffer_unmap(buf_atoms);

    void* p_meta = vme_buffer_map(buf_meta);
    memcpy(p_meta, meta, count * sizeof(VmeMoleculeMeta));
    vme_buffer_unmap(buf_meta);

    // 5. Prepare Output Structure
    VmeBatchProperties props;
    vme_props_init(&props, count);

    // 6. Dispatch
    printf("[GPU] Dispatching Compute Shader...\n");
    vme_prop_dispatch(prop_ctx, buf_atoms, buf_meta, count, &props);
    printf("[GPU] Done.\n");

    // 7. Verify Results
        printf("\n=== Validation Results ===\n");
        printf("%-25s | %-10s | %-10s | %-10s\n", "Molecule", "LogP (GPU)", "MW (GPU)", "TPSA (GPU)");
        printf("-------------------------------------------------------------------\n");
    
        int failures = 0;
        for (int i = 0; i < count; i++) {
            printf("%-25s | %10.4f | %10.4f | %10.4f\n", 
            molecules[i], props.logp[i], props.mw[i], props.tpsa[i]);
        
        // Basic sanity checks
        if (props.mw[i] <= 0) failures++;
        if (i == 0) { // Ethanol CCO (2 C, 1 O) - No implicit H in SWAR yet
             // Heavy MW: 2*12.011 + 15.999 = 24.022 + 15.999 = 40.021
             if (!is_close(props.mw[i], 40.021f, 0.1f)) {
                 printf("  [FAIL] Ethanol Heavy MW mismatch. Expected ~40.02, got %.4f\n", props.mw[i]);
                 failures++;
             } else {
                 printf("  [PASS] Ethanol Heavy MW correct (implicit H pending validation logic)\n");
             }
        }
    }

    // 8. Cleanup
    vme_props_free(&props);
    vme_buffer_destroy(engine, buf_atoms);
    vme_buffer_destroy(engine, buf_meta);
    free(atoms); free(meta); free(row_ptr); free(col_idx); free(bond_types);
    
    vme_prop_context_destroy(prop_ctx);
    vme_destroy(engine);

    if (failures == 0) {
        printf("\n[SUCCESS] All checks passed.\n");
        return 0;
    } else {
        printf("\n[FAILURE] %d checks failed.\n", failures);
        return 1;
    }
}
