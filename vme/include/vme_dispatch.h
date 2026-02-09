#ifndef VME_DISPATCH_H
#define VME_DISPATCH_H

#include "vme_core.h"
#include "vme_properties.h"
#include "vme_protocol.h"

/**
 * @brief Contexto opaco para execução de propriedades moleculares
 * Mantém shaders compilados, buffers de pesos e pipelines.
 */
typedef struct VmePropertyContext VmePropertyContext;

/**
 * @brief Inicializa o subsistema de propriedades do VME.
 * Carrega shaders e prepara tabelas de lookup (LogP, TPSA, MW).
 * @param engine Instância do motor VME inicializada.
 * @return Ponteiro para o contexto ou NULL em caso de erro.
 */
VmePropertyContext* vme_prop_context_init(VmeEngine* engine);

/**
 * @brief Libera todos os recursos do contexto de propriedades.
 */
void vme_prop_context_destroy(VmePropertyContext* ctx);

/**
 * @brief Executa o cálculo paralelo de LogP, TPSA e MW na GPU.
 * 
 * @param ctx Contexto de propriedades.
 * @param buf_atoms Buffer VME contendo os tipos de átomos (binding 0).
 * @param buf_meta Buffer VME contendo metadata das moléculas (binding 1).
 * @param count Número de moléculas no batch.
 * @param out_props Estrutura de destino (deve estar alocada com capacidade >= count).
 *                  Os resultados são copiados da GPU para esta estrutura.
 */
void vme_prop_dispatch(
    VmePropertyContext* ctx,
    VmeBuffer* buf_atoms,
    VmeBuffer* buf_meta,
    int count,
    VmeBatchProperties* out_props
);

#endif // VME_DISPATCH_H
