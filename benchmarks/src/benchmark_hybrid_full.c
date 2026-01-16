/**
 * Benchmark Híbrido: CPU Parse (OpenMP) + GPU Compute (Vulkan)
 * Dataset: ChEMBL Full (2.85M moléculas)
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_bridge.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <omp.h>

#define BATCH_SIZE 10000 // 10k moléculas por dispatch (conservador para APU)
#define MAX_ATOMS_BATCH (BATCH_SIZE * 64) // Média segura de átomos (~640k)
#define ARENA_SIZE_PER_THREAD (10 * 1024 * 1024) // 10 MB por thread OpenMP

// Helper para carregar SPIR-V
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
    printf("=== LIBSML HYBRID BENCHMARK (CPU + GPU) ===\n");
    printf("Dataset: Streaming from stdin\n");
    printf("Batch Size: %d\n", BATCH_SIZE);

    // 1. Inicializar VME (GPU)
    VmeEngine* engine = vme_init();
    if (!engine || !vme_is_ready(engine)) {
        fprintf(stderr, "Failed to init GPU engine\n");
        return 1;
    }

    // 2. Carregar Shader
    size_t spirv_size;
    // Ajuste o caminho conforme necessário na execução
    uint32_t* spirv_code = load_spirv("../../vme/shaders/logp.spv", &spirv_size);
    if (!spirv_code) spirv_code = load_spirv("vme/shaders/logp.spv", &spirv_size);
    if (!spirv_code) {
        fprintf(stderr, "Failed to load shader\n");
        return 1;
    }
    
    // 4 Buffers no Shader: Types, Meta, Weights, Results
    VmeShader* shader = vme_shader_create(engine, spirv_code, spirv_size, 4);
    free(spirv_code);

    // Criar contexto async (2 frames in flight para double buffering)
    VmeComputeContext* computeCtx = vme_compute_context_create(engine, shader, 4, 2);
    if (!computeCtx) {
        fprintf(stderr, "Failed to create compute context\n");
        return 1;
    }

    // 3. Alocar Buffers GPU (Double Buffering: 2x frames)
    // Host Visible para Zero-Copy no Ryzen APU
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkMemoryPropertyFlags props = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    VmeBuffer* bTypes[2];
    VmeBuffer* bMeta[2];
    VmeBuffer* bResults[2];
    bTypes[0] = vme_buffer_create(engine, MAX_ATOMS_BATCH * sizeof(int), usage, props);
    bTypes[1] = vme_buffer_create(engine, MAX_ATOMS_BATCH * sizeof(int), usage, props);
    bMeta[0]  = vme_buffer_create(engine, BATCH_SIZE * sizeof(VmeMoleculeMeta), usage, props);
    bMeta[1]  = vme_buffer_create(engine, BATCH_SIZE * sizeof(VmeMoleculeMeta), usage, props);
    bResults[0] = vme_buffer_create(engine, BATCH_SIZE * sizeof(float), usage, props);
    bResults[1] = vme_buffer_create(engine, BATCH_SIZE * sizeof(float), usage, props);

    // bWeights permanece único (constante, não muda entre batches)
    VmeBuffer* bWeights = vme_buffer_create(engine, 256 * sizeof(float), usage, props);

    if (!bTypes[0] || !bTypes[1] || !bMeta[0] || !bMeta[1] || !bWeights || !bResults[0] || !bResults[1]) {
        fprintf(stderr, "Failed to allocate GPU buffers\n");
        return 1;
    }

    // 4. Configurar Pesos (Tabela Dummy para Benchmark de Throughput)
    float* mappedWeights = (float*)vme_buffer_map(bWeights);
    for(int i=0; i<256; i++) mappedWeights[i] = 1.5f; // Peso dummy
    vme_buffer_unmap(bWeights);

    // Mapear buffers de streaming permanentemente (ambos frames)
    int* mappedAtoms[2];
    VmeMoleculeMeta* mappedMeta[2];
    mappedAtoms[0] = (int*)vme_buffer_map(bTypes[0]);
    mappedAtoms[1] = (int*)vme_buffer_map(bTypes[1]);
    mappedMeta[0] = (VmeMoleculeMeta*)vme_buffer_map(bMeta[0]);
    mappedMeta[1] = (VmeMoleculeMeta*)vme_buffer_map(bMeta[1]);

    // 5. Estruturas CPU
    char** lines = malloc(BATCH_SIZE * sizeof(char*));
    for(int i=0; i<BATCH_SIZE; i++) lines[i] = malloc(4096);

    SmilesGraph** graphs = malloc(BATCH_SIZE * sizeof(SmilesGraph*));

    // 6. Criar Arenas thread-local (uma por thread OpenMP)
    int max_threads = omp_get_max_threads();
    SmilesArena* arenas = malloc(sizeof(SmilesArena) * max_threads);
    for (int i = 0; i < max_threads; i++) {
        smiles_arena_init(&arenas[i], ARENA_SIZE_PER_THREAD);
        if (!arenas[i].buffer) {
            fprintf(stderr, "Failed to allocate arena for thread %d\n", i);
            return 1;
        }
    }

    // --- LOOP PRINCIPAL ---
    long total_processed = 0;
    int eof = 0;
    int batch_idx = 0;

    // Timers para profiling
    double total_time_io = 0.0;
    double total_time_parse = 0.0;
    double total_time_bridge = 0.0;
    double total_time_gpu = 0.0;
    struct timespec t1, t2;

    struct timespec start_all, end_all;
    clock_gettime(CLOCK_MONOTONIC, &start_all);

    while (!eof) {
        int frame = batch_idx % 2;  // Ping-pong: 0 → 1 → 0 → 1

        // A. Leitura (IO Bound - Sequencial)
        clock_gettime(CLOCK_MONOTONIC, &t1);
        int count = 0;
        for (int i = 0; i < BATCH_SIZE; i++) {
            if (fgets(lines[i], 4096, stdin) == NULL) {
                eof = 1;
                break;
            }
            lines[i][strcspn(lines[i], "\n")] = 0;
            count++;
        }
        if (count == 0) break;
        clock_gettime(CLOCK_MONOTONIC, &t2);
        total_time_io += (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;

        // B. Parse (CPU Compute - OpenMP com ARENA)
        clock_gettime(CLOCK_MONOTONIC, &t1);
        #pragma omp parallel for schedule(dynamic)
        for (int i = 0; i < count; i++) {
            int tid = omp_get_thread_num();
            graphs[i] = smiles_parse_into(lines[i], &arenas[tid], 0);
        }
        clock_gettime(CLOCK_MONOTONIC, &t2);
        total_time_parse += (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;

        // C. Bridge (Memory Bound - Serialização para buffer do frame atual)
        clock_gettime(CLOCK_MONOTONIC, &t1);
        int atom_offset = 0;
        vme_bridge_transfer(graphs, count, mappedAtoms[frame], mappedMeta[frame], &atom_offset);
        clock_gettime(CLOCK_MONOTONIC, &t2);
        total_time_bridge += (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;

        // D. Reset Arenas (Libera memória do batch - O(1) cleanup)
        for (int i = 0; i < max_threads; i++) {
            smiles_arena_reset(&arenas[i]);
        }

        // E. GPU Dispatch ASSÍNCRONO (retorna imediatamente)
        clock_gettime(CLOCK_MONOTONIC, &t1);
        VmeBuffer* currentBuffers[4] = {bTypes[frame], bMeta[frame], bWeights, bResults[frame]};
        uint32_t groups = (count + 63) / 64;
        vme_compute_dispatch_async(computeCtx, currentBuffers, groups, 1, 1);
        clock_gettime(CLOCK_MONOTONIC, &t2);
        total_time_gpu += (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;

        batch_idx++;
        total_processed += count;
        if (total_processed % 1000000 < BATCH_SIZE) {
            printf("Processed: %ld molecules...\n", total_processed);
        }
    }

    // Aguardar conclusão de todos frames em flight
    clock_gettime(CLOCK_MONOTONIC, &t1);
    vme_compute_context_wait(computeCtx, UINT32_MAX);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    double time_final_sync = (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;

    clock_gettime(CLOCK_MONOTONIC, &end_all);
    double elapsed = (end_all.tv_sec - start_all.tv_sec) +
                     (end_all.tv_nsec - start_all.tv_nsec) / 1e9;

    printf("\n=== RESULTS ===\n");
    printf("Total Time: %.4f s\n", elapsed);
    printf("Throughput: %.0f mol/s\n", total_processed / elapsed);
    printf("\n=== PROFILING BREAKDOWN ===\n");
    printf("IO (stdin):       %.4f s (%.1f%%)\n", total_time_io, 100.0 * total_time_io / elapsed);
    printf("Parse (CPU):      %.4f s (%.1f%%)\n", total_time_parse, 100.0 * total_time_parse / elapsed);
    printf("Bridge (CPU→GPU): %.4f s (%.1f%%)\n", total_time_bridge, 100.0 * total_time_bridge / elapsed);
    printf("GPU Dispatch:     %.4f s (%.1f%%)\n", total_time_gpu, 100.0 * total_time_gpu / elapsed);
    printf("Final GPU Sync:   %.4f s (%.1f%%)\n", time_final_sync, 100.0 * time_final_sync / elapsed);
    double accounted = total_time_io + total_time_parse + total_time_bridge + total_time_gpu + time_final_sync;
    printf("Other (overhead): %.4f s (%.1f%%)\n", elapsed - accounted, 100.0 * (elapsed - accounted) / elapsed);

    // Cleanup
    for (int i = 0; i < max_threads; i++) {
        smiles_arena_destroy(&arenas[i]);
    }
    free(arenas);

    vme_compute_context_destroy(engine, computeCtx);
    vme_buffer_destroy(engine, bTypes[0]);
    vme_buffer_destroy(engine, bTypes[1]);
    vme_buffer_destroy(engine, bMeta[0]);
    vme_buffer_destroy(engine, bMeta[1]);
    vme_buffer_destroy(engine, bWeights);
    vme_buffer_destroy(engine, bResults[0]);
    vme_buffer_destroy(engine, bResults[1]);
    vme_shader_destroy(engine, shader);
    vme_destroy(engine);
    
    return 0;
}
