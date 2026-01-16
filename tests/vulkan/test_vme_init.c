#include <stdio.h>
#include <assert.h>
#include "vme_core.h"

int main() {
    printf("Teste: Seleção de GPU e Device...\n");
    VmeEngine* engine = vme_init();
    if (engine == NULL) {
        fprintf(stderr, "FALHA: vme_init null\n");
        return 1;
    }
    
    const char* gpu_name = vme_get_gpu_name(engine);
    if (gpu_name) {
        printf("Sucesso: GPU detectada: %s\n", gpu_name);
    } else {
        fprintf(stderr, "FALHA: Nenhuma GPU detectada\n");
        vme_destroy(engine);
        return 1;
    }

    if (vme_is_ready(engine)) {
        printf("Sucesso: Engine pronta para computação.\n");
    } else {
        fprintf(stderr, "FALHA: Engine não está pronta para computação.\n");
        vme_destroy(engine);
        return 1;
    }

    vme_destroy(engine);
    printf("Sucesso: Cleanup.\n");
    return 0;
}