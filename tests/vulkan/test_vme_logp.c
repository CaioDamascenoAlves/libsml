#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "vme_core.h"

uint32_t* load_spirv(const char* filename, size_t* size) {
    FILE* f = fopen(filename, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint32_t* code = malloc(*size);
    fread(code, 1, *size, f);
    fclose(f);
    return code;
}

int main() {
    printf("Teste: Batch LogP on GPU...\n");
    VmeEngine* engine = vme_init();
    if (!engine) return 1;

    size_t spirv_size;
    uint32_t* spirv_code = load_spirv("vme/shaders/logp.spv", &spirv_size);
    if (!spirv_code) {
        fprintf(stderr, "FALHA: logp.spv not found\n");
        vme_destroy(engine);
        return 1;
    }

    VmeShader* shader = vme_shader_create(engine, spirv_code, spirv_size, 4);
    free(spirv_code);

    // Mock Data
    int atom_types[] = {1, 2, 1, 3, 0};
    int molecule_offsets[] = {0, 3, 5};
    float weights[] = {0.1f, 0.5f, 1.5f, 2.0f};
    float results_mem[2] = {0, 0};

    VmeBuffer* bTypes = vme_buffer_create(engine, sizeof(atom_types), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* bOffsets = vme_buffer_create(engine, sizeof(molecule_offsets), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* bWeights = vme_buffer_create(engine, sizeof(weights), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* bResults = vme_buffer_create(engine, sizeof(results_mem), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    memcpy(vme_buffer_map(bTypes), atom_types, sizeof(atom_types));
    memcpy(vme_buffer_map(bOffsets), molecule_offsets, sizeof(molecule_offsets));
    memcpy(vme_buffer_map(bWeights), weights, sizeof(weights));
    vme_buffer_unmap(bTypes); vme_buffer_unmap(bOffsets); vme_buffer_unmap(bWeights);

    VmeBuffer* buffers[] = {bTypes, bOffsets, bWeights, bResults};
    // Run for 2 molecules (1 workgroup since local_size_x=64 covers 2)
    vme_compute_run(engine, shader, buffers, 4, 1, 1, 1);

    float* output = (float*)vme_buffer_map(bResults);
    printf("Mol 0 LogP: %f (Expected 2.5)\n", output[0]);
    printf("Mol 1 LogP: %f (Expected 2.1)\n", output[1]);

    assert(output[0] > 2.49 && output[0] < 2.51);
    assert(output[1] > 2.09 && output[1] < 2.11);
    vme_buffer_unmap(bResults);

    printf("Sucesso: Batch LogP calculado na GPU.\n");

    vme_buffer_destroy(engine, bTypes);
    vme_buffer_destroy(engine, bOffsets);
    vme_buffer_destroy(engine, bWeights);
    vme_buffer_destroy(engine, bResults);
    vme_shader_destroy(engine, shader);
    vme_destroy(engine);
    return 0;
}