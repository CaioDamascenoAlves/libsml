#include <stdio.h>
#include <assert.h>
#include "vme_core.h"

int main() {
    printf("Teste: Init VME...\n");
    VmeEngine* engine = vme_init();
    if (engine == NULL) {
        fprintf(stderr, "FALHA: vme_init null\n");
        return 1;
    }
    printf("Sucesso: Init.\n");
    vme_destroy(engine);
    printf("Sucesso: Destroy.\n");
    return 0;
}
