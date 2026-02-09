#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <omp.h>
#include <math.h>

#include "../include/vme_core.h"
#include "../include/vme_dispatch.h"
#include "../include/vme_swar_parser.h"
#include "../include/vme_connectivity.h"
#include "../../include/smiles.h"

// Tamanho do batch por thread antes de enviar para GPU
// 50k moléculas * 12 threads = ~600k em voo. GPU aguenta tranquilo.
#define THREAD_BATCH_SIZE 50000 
#define MAX_ATOMS_PER_BATCH (THREAD_BATCH_SIZE * 60) 

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

int main() {
    const char* filename = "../../benchmarks/datasets/chembl/chembl_smiles_only.txt";
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printf("Error: Could not open %s\n", filename);
        return 1;
    }

    struct stat st;
    fstat(fd, &st);
    size_t size = st.st_size;

    char* data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    printf("=== VME Hybrid Benchmark (OpenMP CPU + Vulkan GPU) ===\n");
    printf("Dataset: %s (%.2f MB)\n", filename, size / (1024.0 * 1024.0));

    // 1. Init GPU (Single Context Shared)
    VmeEngine* engine = vme_init();
    if (!vme_is_ready(engine)) return 1;
    printf("[Init] GPU: %s\n", vme_get_gpu_name(engine));

    VmePropertyContext* prop_ctx = vme_prop_context_init(engine);
    if (!prop_ctx) return 1;

    // Buffer pools para upload (evitar alocar/desalocar VmeBuffer a cada batch)
    // Para simplificar, vamos criar VmeBuffers temporários dentro do critical section
    // ou usar um pool protegido. A criação de buffer Vulkan tem overhead, 
    // mas comparado ao parsing de 50k moléculas, é aceitável para este teste.

    int max_threads = omp_get_max_threads();
    printf("[Init] Threads: %d\n", max_threads);

    long total_mols = 0;
    double start_time = get_time_ms();

    #pragma omp parallel reduction(+:total_mols)
    {
        // --- Thread Local Storage (Parsing Buffers) ---
        int32_t* loc_atoms = malloc(MAX_ATOMS_PER_BATCH * sizeof(int32_t));
        VmeMoleculeMeta* loc_meta = malloc(THREAD_BATCH_SIZE * sizeof(VmeMoleculeMeta));
        
        // Connectivity dummies
        uint32_t* d_row = malloc((MAX_ATOMS_PER_BATCH + 1) * sizeof(uint32_t));
        uint32_t* d_col = malloc(MAX_ATOMS_PER_BATCH * sizeof(uint32_t));
        uint8_t* d_bond = malloc(MAX_ATOMS_PER_BATCH * sizeof(uint8_t));

        VmeBatchProperties loc_props;
        vme_props_init(&loc_props, THREAD_BATCH_SIZE);

        // --- Calculate Chunk (Logica do benchmark OpenMP) ---
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        size_t chunk_size = size / nthreads;
        const char* chunk_start = data + (tid * chunk_size);
        const char* chunk_end = data + ((tid + 1) * chunk_size);
        if (tid == nthreads - 1) chunk_end = data + size;

        if (tid != 0) {
            while (chunk_start < chunk_end && *chunk_start != '\n') chunk_start++;
            if (chunk_start < chunk_end) chunk_start++;
        }
        
        const char* process_end = chunk_end;
        if (tid != nthreads - 1) {
             while (process_end < (data + size) && *process_end != '\n') process_end++;
        }

        const char* ptr = chunk_start;
        int batch_count = 0;
        int atom_offset = 0;

        while (ptr < process_end && ptr != NULL && *ptr != '\0') {
            VmeMoleculeMeta m = {0};
            
            // Check capacity
            if (atom_offset + 100 > MAX_ATOMS_PER_BATCH) {
                // Batch full (atoms limit), force dispatch
                goto dispatch;
            }

            const char* next = vme_swar_extract_bonds(
                ptr,
                loc_atoms, d_row, d_col, d_bond, &m,
                atom_offset, 0,
                MAX_ATOMS_PER_BATCH, MAX_ATOMS_PER_BATCH
            );

            if (m.atom_count > 0) {
                loc_meta[batch_count] = m;
                atom_offset += m.atom_count;
                batch_count++;
            }
            
            ptr = next;

            // Dispatch conditions
            if (batch_count >= THREAD_BATCH_SIZE || ptr >= process_end || ptr == NULL) {
                dispatch:
                if (batch_count > 0) {
                    // --- CRITICAL SECTION: GPU DISPATCH ---
                    // Serializamos o acesso à GPU para evitar race condition no CommandBuffer/Queue
                    // Como o parsing é 90% do tempo, isso não deve travar muito.
                    #pragma omp critical
                    {
                        // 1. Create GPU buffers (Transient)
                        VmeBuffer* b_atoms = vme_buffer_create(engine, atom_offset * sizeof(int32_t), 
                            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
                        
                        VmeBuffer* b_meta = vme_buffer_create(engine, batch_count * sizeof(VmeMoleculeMeta), 
                            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

                        // 2. Upload
                        void* p = vme_buffer_map(b_atoms);
                        memcpy(p, loc_atoms, atom_offset * sizeof(int32_t));
                        vme_buffer_unmap(b_atoms);

                        p = vme_buffer_map(b_meta);
                        memcpy(p, loc_meta, batch_count * sizeof(VmeMoleculeMeta));
                        vme_buffer_unmap(b_meta);

                        // 3. Compute
                        vme_prop_dispatch(prop_ctx, b_atoms, b_meta, batch_count, &loc_props);

                        // 4. Cleanup GPU (Transient)
                        vme_buffer_destroy(engine, b_atoms);
                        vme_buffer_destroy(engine, b_meta);
                    } // End critical

                    total_mols += batch_count;
                    batch_count = 0;
                    atom_offset = 0;
                }
                
                if (ptr == NULL) break;
            }
        }

        // Cleanup Thread Local
        free(loc_atoms); free(loc_meta);
        free(d_row); free(d_col); free(d_bond);
        vme_props_free(&loc_props);
    }

    double elapsed = get_time_ms() - start_time;
    double seconds = elapsed / 1000.0;

    printf("\n=== Results ===\n");
    printf("Total Molecules: %ld\n", total_mols);
    printf("Total Time:      %.2f s\n", seconds);
    printf("Throughput:      %.2f M molecules/s\n", (total_mols / 1000000.0) / seconds);

    vme_prop_context_destroy(prop_ctx);
    vme_destroy(engine);
    munmap(data, size);
    close(fd);

    return 0;
}
