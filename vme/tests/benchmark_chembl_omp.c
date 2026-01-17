/**
 * Benchmark Multithread: ChEMBL Full Dataset (2.85M molecules)
 * Usando OpenMP + SWAR Connectivity Parser
 */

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
#include "../include/vme_connectivity.h"

static inline double get_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

// Dummy call to ensure LUT is initialized safely
void warmup_lut() {
    int32_t atoms[10];
    uint32_t row_ptr[10];
    uint32_t col_idx[10];
    uint8_t bond_types[10];
    VmeMoleculeMeta meta;
    vme_swar_extract_bonds("C", atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, 10, 10);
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

    // Warmup LUT (Serial)
    warmup_lut();

    int max_threads = omp_get_max_threads();
    printf("=== ChEMBL Multithread Benchmark (OpenMP) ===\n");
    printf("Dataset size: %.2f MB\n", size / (1024.0 * 1024.0));
    printf("Threads:      %d\n", max_threads);

    long total_mols = 0;
    double start = get_time_ms();

    #pragma omp parallel reduction(+:total_mols)
    {
        // 1. Thread-Local Buffers (Reuse for all molecules in this thread)
        int max_atoms = 4096;
        int max_edges = 8192;
        int32_t* atoms = (int32_t*)malloc(max_atoms * sizeof(int32_t));
        uint32_t* row_ptr = (uint32_t*)malloc((max_atoms + 1) * sizeof(uint32_t));
        uint32_t* col_idx = (uint32_t*)malloc(max_edges * sizeof(uint32_t));
        uint8_t* bond_types = (uint8_t*)malloc(max_edges * sizeof(uint8_t));

        // 2. Calculate Chunk
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        
        size_t chunk_size = size / nthreads;
        const char* chunk_start = data + (tid * chunk_size);
        const char* chunk_end = data + ((tid + 1) * chunk_size);
        if (tid == nthreads - 1) chunk_end = data + size; // Last thread takes remainder

        // 3. Adjust Boundaries (Skip to next newline if not at start)
        if (tid != 0) {
            while (chunk_start < chunk_end && *chunk_start != '\n') {
                chunk_start++;
            }
            if (chunk_start < chunk_end) chunk_start++; // Skip the \n itself
        }

        // Adjust end: process until next newline of the NEXT chunk (overlap safety)
        // Actually, easiest is: process until chunk_end, THEN continue until \n
        // But we must stop exactly where the next thread starts.
        // Rule: A thread processes [adjusted_start, adjusted_end)
        // My adjusted_start logic is: "Start after the first \n inside my raw block"
        // So I must process until the first \n inside the NEXT block.
        
        const char* process_end = chunk_end;
        if (tid != nthreads - 1) {
             while (process_end < (data + size) && *process_end != '\n') {
                 process_end++;
             }
             // Include the newline in processing? No, ptr loop handles it.
             // Just need to ensure we cover the molecule crossing the boundary.
        }

        // 4. Processing Loop
        const char* ptr = chunk_start;
        long local_count = 0;

        while (ptr < process_end && ptr != NULL) {
            // Safety check for EOF
            if (*ptr == '\0') break;

            VmeMoleculeMeta meta = {0};
            ptr = vme_swar_extract_bonds(
                ptr, atoms, row_ptr, col_idx, bond_types, &meta,
                0, 0, max_atoms, max_edges
            );
            
            if (meta.atom_count > 0) local_count++;
        }

        total_mols += local_count;

        free(atoms); free(row_ptr); free(col_idx); free(bond_types);
    }

    double elapsed_ms = get_time_ms() - start;
    double seconds = elapsed_ms / 1000.0;

    printf("\nResults (OpenMP):\n");
    printf("---------------------------\n");
    printf("Total Molecules: %ld\n", total_mols);
    printf("Total Time:      %.2f ms\n", elapsed_ms);
    printf("Throughput:      %.2f M molecules/s\n", (total_mols / 1000000.0) / seconds);
    printf("                 %.0f molecules/s\n", total_mols / seconds);

    munmap(data, size);
    close(fd);

    return 0;
}
