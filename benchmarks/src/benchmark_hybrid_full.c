#define _GNU_SOURCE
/**
 * Benchmark Híbrido ULTRA-SPEED: SWAR Fused Parser + Parallel SIMD Scanner
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include "../../vme/include/vme_core.h"
#include "../../vme/include/vme_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <omp.h>
#include <sys/sysinfo.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define DEFAULT_BATCH_SIZE 16384
#define MAX_BATCH_SIZE 50000
#define AVG_ATOMS_PER_MOL 64

// Protótipos
const char* vme_swar_parse_fused(
    const char* restrict input,
    const char* restrict end_ptr,
    int32_t* restrict mapped_atoms,
    VmeMoleculeMeta* restrict meta,
    int base_atom_offset,
    int max_atoms
);

size_t vme_parallel_scan_offsets(
    const char* restrict data,
    size_t size,
    const char*** out_offsets
);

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

int parse_batch_size(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--batch-size") == 0 && i + 1 < argc) {
            return atoi(argv[i + 1]);
        }
    }
    return DEFAULT_BATCH_SIZE;
}

int main(int argc, char** argv) {
    omp_set_num_threads(4);
    int BATCH_SIZE = parse_batch_size(argc, argv);
    int MAX_ATOMS_BATCH = BATCH_SIZE * AVG_ATOMS_PER_MOL;
    
    const char* filename = NULL;
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') { filename = argv[i]; break; }
    }

    if (!filename) {
        fprintf(stderr, "Usage: %s <dataset.txt> [--batch-size N]\n", argv[0]);
        return 1;
    }

    // 1. mmap
    int fd = open(filename, O_RDONLY);
    struct stat sb;
    fstat(fd, &sb);
    size_t file_size = sb.st_size;
    const char* mmap_ptr = mmap(NULL, file_size, PROT_READ, MAP_PRIVATE, fd, 0);
    madvise((void*)mmap_ptr, file_size, MADV_SEQUENTIAL | MADV_WILLNEED);
    close(fd);

    // 2. Parallel Pre-scan
    printf("=== LIBSML ULTRA-SPEED BENCHMARK ===\n");
    struct timespec t1, t2, start_all, end_all;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    const char** all_offsets = NULL;
    size_t total_molecules = vme_parallel_scan_offsets(mmap_ptr, file_size, &all_offsets);
    clock_gettime(CLOCK_MONOTONIC, &t2);
    double scan_time = (t2.tv_sec - t1.tv_sec) + (t2.tv_nsec - t1.tv_nsec) / 1e9;
    printf("Scan: Found %zu molecules in %.4f s (%.1f M/s)\n", total_molecules, scan_time, (total_molecules/1e6)/scan_time);

    // 3. Init VME
    VmeEngine* engine = vme_init();
    size_t spirv_size;
    uint32_t* spirv_code = load_spirv("../../vme/shaders/logp_optimized.spv", &spirv_size);
    if (!spirv_code) spirv_code = load_spirv("vme/shaders/logp_optimized.spv", &spirv_size);
    VmeShader* shader = vme_shader_create(engine, spirv_code, spirv_size, 4);
    VmeComputeContext* computeCtx = vme_compute_context_create(engine, shader, 4, 2);

    VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkMemoryPropertyFlags props = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VmeBuffer *bTypes[2], *bMeta[2], *bResults[2];
    for(int i=0; i<2; i++) {
        bTypes[i] = vme_buffer_create(engine, MAX_ATOMS_BATCH * sizeof(int), usage, props);
        bMeta[i] = vme_buffer_create(engine, BATCH_SIZE * sizeof(VmeMoleculeMeta), usage, props);
        bResults[i] = vme_buffer_create(engine, BATCH_SIZE * sizeof(float), usage, props);
    }
    VmeBuffer* bWeights = vme_buffer_create(engine, 256 * sizeof(float), usage, props);

    int32_t *mappedAtoms[2];
    VmeMoleculeMeta *mappedMeta[2];
    for(int i=0; i<2; i++) {
        mappedAtoms[i] = (int32_t*)vme_buffer_map(bTypes[i]);
        mappedMeta[i] = (VmeMoleculeMeta*)vme_buffer_map(bMeta[i]);
    }

    // 4. Main Loop
    const char* end_ptr = mmap_ptr + file_size;
    size_t processed = 0;
    int batch_idx = 0;
    clock_gettime(CLOCK_MONOTONIC, &start_all);

    while (processed < total_molecules) {
        int frame = batch_idx % 2;
        int count = (total_molecules - processed > (size_t)BATCH_SIZE) ? BATCH_SIZE : (int)(total_molecules - processed);

        #pragma omp parallel for schedule(static)
        for (int i = 0; i < count; i++) {
            vme_swar_parse_fused(all_offsets[processed + i], end_ptr, mappedAtoms[frame], &mappedMeta[frame][i], i * AVG_ATOMS_PER_MOL, MAX_ATOMS_BATCH);
        }

        VmeBuffer* curB[4] = {bTypes[frame], bMeta[frame], bWeights, bResults[frame]};
        vme_compute_dispatch_async(computeCtx, curB, (count + 63)/64, 1, 1);
        
        processed += count;
        batch_idx++;
    }

    vme_compute_context_wait(computeCtx, UINT32_MAX);
    clock_gettime(CLOCK_MONOTONIC, &end_all);
    double elapsed = (end_all.tv_sec - start_all.tv_sec) + (end_all.tv_nsec - start_all.tv_nsec) / 1e9;

    printf("\n=== FINAL RESULTS ===\n");
    printf("Throughput: %.2f M mol/s\n", (total_molecules/1e6) / elapsed);
    printf("Total Time: %.4f s\n", elapsed);

    // Cleanup
    munmap((void*)mmap_ptr, file_size);
    free(all_offsets);
    vme_compute_context_destroy(engine, computeCtx);
    vme_destroy(engine);
    return 0;
}