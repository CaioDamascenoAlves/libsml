#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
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
    printf("Teste: Execução de Compute Shader...\n");
    VmeEngine* engine = vme_init();
    if (!engine) return 1;

    size_t spirv_size;
    uint32_t* spirv_code = load_spirv("vme/shaders/multiply.spv", &spirv_size);
    if (!spirv_code) {
        fprintf(stderr, "FALHA: Não foi possível carregar multiply.spv\n");
        vme_destroy(engine);
        return 1;
    }

    VmeShader* shader = vme_shader_create(engine, spirv_code, spirv_size, 1);
    free(spirv_code);
    if (!shader) {
        fprintf(stderr, "FALHA: vme_shader_create null\n");
        vme_destroy(engine);
        return 1;
    }

    const uint32_t count = 1024;
    size_t buf_size = count * sizeof(float);
    VmeBuffer* buffer = vme_buffer_create(engine, buf_size, 
                                        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 
                                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    
    float* data = (float*)vme_buffer_map(buffer);
    for (uint32_t i = 0; i < count; i++) data[i] = (float)i;
    vme_buffer_unmap(buffer);

    // Run shader: 1024 elements / 256 local_size = 4 workgroups
    VmeBuffer* buffers[] = {buffer};
    vme_compute_run(engine, shader, buffers, 1, 4, 1, 1);

    data = (float*)vme_buffer_map(buffer);
    for (uint32_t i = 0; i < count; i++) {
        if (data[i] != (float)i * 2.0f) {
            fprintf(stderr, "FALHA: Dado incorreto no índice %u: %f != %f\n", i, data[i], (float)i * 2.0f);
            vme_buffer_destroy(engine, buffer);
            vme_shader_destroy(engine, shader);
            vme_destroy(engine);
            return 1;
        }
    }
    vme_buffer_unmap(buffer);

    printf("Sucesso: Compute shader executado corretamente.\n");

    vme_buffer_destroy(engine, buffer);
    vme_shader_destroy(engine, shader);
    vme_destroy(engine);
    return 0;
}
