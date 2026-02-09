#include "../include/vme_dispatch.h"
#include "../../include/smiles.h" // Para constantes de atom types
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Definição interna do contexto
struct VmePropertyContext {
    VmeEngine* engine;
    VmeShader* shader; // multi_descriptor.comp
    
    // Buffers de Pesos (Constantes/Uniforms)
    VmeBuffer* buf_weights_logp;
    VmeBuffer* buf_weights_tpsa;
    VmeBuffer* buf_weights_mw;
    
    // Buffers de Saída (Staging/Resultados na GPU)
    // Serão criados sob demanda ou pré-alocados para um tamanho fixo?
    // Vamos alocar dinamicamente no dispatch ou manter um pool.
    // Por simplicidade, alocamos buffers grandes fixos (ex: 1M moléculas) ou redimensionamos.
    // Vamos usar alocação dinâmica por batch para começar.
};

// Carrega arquivo binário (SPV)
static uint32_t* load_spv(const char* filename, size_t* size) {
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

// Inicializa tabelas de pesos
static void init_weights(float* logp, float* tpsa, float* mw) {
    // Zerar tudo primeiro
    for(int i=0; i<256; i++) {
        logp[i] = 0.0f;
        tpsa[i] = 0.0f;
        mw[i] = 0.0f;
    }

    // --- LOGP (Wildman-Crippen Simplificado) ---
    // Valores baseados em smiles.h
    logp[SMILES_ATOM_C]  = 0.441524f;
    logp[SMILES_ATOM_H]  = 0.000000f;
    logp[SMILES_ATOM_O]  = -0.714565f;
    logp[SMILES_ATOM_N]  = -0.594092f;
    logp[SMILES_ATOM_S]  = 0.300000f;
    logp[SMILES_ATOM_P]  = 0.300000f;
    logp[SMILES_ATOM_Cl] = 0.109269f;
    logp[SMILES_ATOM_Br] = 0.730781f;
    // Intercept não entra aqui, deve ser somado depois ou distribuído?
    // O shader faz soma. O intercept é global. 
    // Podemos adicionar o intercept/atom_count em cada átomo? Não.
    // O shader multi_descriptor não tem suporte a bias global. 
    // Vamos ignorar intercept por enquanto ou tratar no post-process CPU.

    // --- MOLECULAR WEIGHT (NIST) ---
    mw[SMILES_ATOM_C]  = 12.011f;
    mw[SMILES_ATOM_H]  = 1.008f;
    mw[SMILES_ATOM_N]  = 14.007f;
    mw[SMILES_ATOM_O]  = 15.999f;
    mw[SMILES_ATOM_S]  = 32.06f;
    mw[SMILES_ATOM_P]  = 30.974f;
    mw[SMILES_ATOM_Cl] = 35.45f;
    mw[SMILES_ATOM_Br] = 79.904f;
    mw[SMILES_ATOM_F]  = 18.998f;
    mw[SMILES_ATOM_I]  = 126.90f;

    // --- TPSA (Aproximação por Elemento - Incorreto mas placeholder) ---
    // O ideal seria o shader ter lógica.
    tpsa[SMILES_ATOM_O] = 17.07f; // Valor médio (Carbonyl)
    tpsa[SMILES_ATOM_N] = 12.89f; // Valor médio (Amine/Aromatic)
    tpsa[SMILES_ATOM_S] = 25.30f; // Thioether
    tpsa[SMILES_ATOM_P] = 9.81f;  // Phosphorous (generic)
}

VmePropertyContext* vme_prop_context_init(VmeEngine* engine) {
    if (!engine) return NULL;
    VmePropertyContext* ctx = calloc(1, sizeof(VmePropertyContext));
    ctx->engine = engine;

    // 1. Carregar Shader
    size_t codeSize;
    uint32_t* code = load_spv("../../vme/shaders/multi_descriptor.spv", &codeSize);
    if (!code) {
        // Tentar caminho relativo alternativo (caso rodando de vme/tests)
        code = load_spv("../shaders/multi_descriptor.spv", &codeSize);
    }
    if (!code) {
        printf("[VME] Error: Could not load multi_descriptor.spv\n");
        free(ctx); return NULL;
    }

    // Criar shader (8 bindings)
    ctx->shader = vme_shader_create(engine, code, codeSize, 8);
    free(code);
    if (!ctx->shader) { free(ctx); return NULL; }

    // 2. Criar e Preencher Buffers de Pesos (Host Visible, Coherent)
    size_t weightSize = 256 * sizeof(float);
    ctx->buf_weights_logp = vme_buffer_create(engine, weightSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    ctx->buf_weights_tpsa = vme_buffer_create(engine, weightSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    ctx->buf_weights_mw   = vme_buffer_create(engine, weightSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    if (!ctx->buf_weights_logp || !ctx->buf_weights_tpsa || !ctx->buf_weights_mw) {
        vme_prop_context_destroy(ctx);
        return NULL;
    }

    // Preencher dados
    float* p_logp = vme_buffer_map(ctx->buf_weights_logp);
    float* p_tpsa = vme_buffer_map(ctx->buf_weights_tpsa);
    float* p_mw   = vme_buffer_map(ctx->buf_weights_mw);
    
    if (p_logp && p_tpsa && p_mw) {
        init_weights(p_logp, p_tpsa, p_mw);
    }
    
    vme_buffer_unmap(ctx->buf_weights_logp);
    vme_buffer_unmap(ctx->buf_weights_tpsa);
    vme_buffer_unmap(ctx->buf_weights_mw);

    return ctx;
}

void vme_prop_context_destroy(VmePropertyContext* ctx) {
    if (!ctx) return;
    vme_buffer_destroy(ctx->engine, ctx->buf_weights_logp);
    vme_buffer_destroy(ctx->engine, ctx->buf_weights_tpsa);
    vme_buffer_destroy(ctx->engine, ctx->buf_weights_mw);
    vme_shader_destroy(ctx->engine, ctx->shader);
    free(ctx);
}

void vme_prop_dispatch(
    VmePropertyContext* ctx,
    VmeBuffer* buf_atoms,
    VmeBuffer* buf_meta,
    int count,
    VmeBatchProperties* out_props
) {
    if (!ctx || !buf_atoms || !buf_meta || count <= 0 || !out_props) return;

    // 1. Criar Buffers de Saída (Temporários para este batch)
    // Nota: Em produção, usaríamos um pool persistente para evitar alloc/free a cada frame
    size_t resultSize = count * sizeof(float);
    VmeEngine* engine = ctx->engine;
    
    VmeBuffer* buf_res_logp = vme_buffer_create(engine, resultSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_res_tpsa = vme_buffer_create(engine, resultSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VmeBuffer* buf_res_mw   = vme_buffer_create(engine, resultSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    if (!buf_res_logp || !buf_res_tpsa || !buf_res_mw) {
        // Error handling cleanup
        if (buf_res_logp) vme_buffer_destroy(engine, buf_res_logp);
        if (buf_res_tpsa) vme_buffer_destroy(engine, buf_res_tpsa);
        if (buf_res_mw)   vme_buffer_destroy(engine, buf_res_mw);
        return;
    }

    // 2. Setup Dispatch
    // Array de buffers para os 8 bindings
    VmeBuffer* buffers[8];
    buffers[0] = buf_atoms;
    buffers[1] = buf_meta;
    buffers[2] = ctx->buf_weights_logp;
    buffers[3] = ctx->buf_weights_tpsa;
    buffers[4] = ctx->buf_weights_mw;
    buffers[5] = buf_res_logp;
    buffers[6] = buf_res_tpsa;
    buffers[7] = buf_res_mw;

    // Calcular grupos de trabalho (64 threads per group)
    uint32_t groupsX = (count + 63) / 64;

    // 3. Executar
    vme_compute_run(engine, ctx->shader, buffers, 8, groupsX, 1, 1);

    // 4. Ler Resultados
    float* res_logp = vme_buffer_map(buf_res_logp);
    float* res_tpsa = vme_buffer_map(buf_res_tpsa);
    float* res_mw   = vme_buffer_map(buf_res_mw);

    if (res_logp && res_tpsa && res_mw) {
        // Copiar para estrutura de saída (Host)
        // Se out_props tem capacidade suficiente
        int copy_count = (count < out_props->capacity) ? count : out_props->capacity;
        
        memcpy(out_props->logp, res_logp, copy_count * sizeof(float));
        memcpy(out_props->tpsa, res_tpsa, copy_count * sizeof(float));
        memcpy(out_props->mw,   res_mw,   copy_count * sizeof(float));
        
        out_props->count = copy_count;

        // Add LogP Intercept (Global Offset) - CPU post-process
        const float LOGP_INTERCEPT = -0.003941f;
        for(int i=0; i<copy_count; i++) {
            out_props->logp[i] += LOGP_INTERCEPT;
        }
    }

    // 5. Cleanup
    vme_buffer_destroy(engine, buf_res_logp);
    vme_buffer_destroy(engine, buf_res_tpsa);
    vme_buffer_destroy(engine, buf_res_mw);
}
