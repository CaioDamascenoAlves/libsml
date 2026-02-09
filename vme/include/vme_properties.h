#ifndef VME_PROPERTIES_H
#define VME_PROPERTIES_H

#include <stdint.h>

/**
 * @brief Estrutura para resultados de propriedades em lote
 * Layout SoA (Structure of Arrays) para facilitar transferência da GPU
 */
typedef struct {
    float* logp;      // LogP values (size: batch_capacity)
    float* tpsa;      // TPSA values (size: batch_capacity)
    float* mw;        // Molecular Weight (size: batch_capacity)
    int count;        // Number of valid results
    int capacity;     // Max capacity
} VmeBatchProperties;

/**
 * @brief Inicializa a estrutura de propriedades
 */
void vme_props_init(VmeBatchProperties* props, int capacity);

/**
 * @brief Libera memória da estrutura
 */
void vme_props_free(VmeBatchProperties* props);

#endif // VME_PROPERTIES_H
