#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "vme_core.h"

int main() {
    printf("Teste: Alocação de Buffer GPU...\n");
    VmeEngine* engine = vme_init();
    if (engine == NULL) return 1;

    size_t size = 1024;
    VmeBuffer* buffer = vme_buffer_create(engine, size, 
                                        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 
                                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    
    if (buffer == NULL) {
        fprintf(stderr, "FALHA: vme_buffer_create null\n");
        vme_destroy(engine);
        return 1;
    }

    assert(vme_buffer_get_size(buffer) == size);

    void* data = vme_buffer_map(buffer);
    if (data == NULL) {
        fprintf(stderr, "FALHA: vme_buffer_map null\n");
        vme_buffer_destroy(engine, buffer);
        vme_destroy(engine);
        return 1;
    }

    const char* msg = "Hello Vulkan GPU!";
    memcpy(data, msg, strlen(msg) + 1);
    
    // In a real scenario, we might want to unmap before GPU use, 
    // but for Host Coherent memory we can keep it mapped or unmap.
    vme_buffer_unmap(buffer);

    printf("Sucesso: Buffer criado, mapeado e escrito.\n");

    vme_buffer_destroy(engine, buffer);
    vme_destroy(engine);
    printf("Sucesso: Cleanup.\n");
    return 0;
}
