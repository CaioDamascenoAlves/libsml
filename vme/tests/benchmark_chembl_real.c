/**
 * Benchmark Real: ChEMBL Full Dataset (2.85M molecules)
 * Usando o novo SWAR Connectivity Parser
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
#include "../include/vme_connectivity.h"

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

    // Mmap o dataset inteiro para evitar gargalo de I/O de disco durante o parse
    char* data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    printf("=== ChEMBL Real-World Benchmark ===\n");
    printf("Dataset size: %.2f MB\n", size / (1024.0 * 1024.0));

    int max_atoms = 1024;
    int max_edges = 2048;
    int32_t* atoms = (int32_t*)malloc(max_atoms * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((max_atoms + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(max_edges * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(max_edges * sizeof(uint8_t));

    long mol_count = 0;
    const char* ptr = data;
    const char* end = data + size;

    double start = get_time_ms();

    while (ptr < end && ptr != NULL) {
        VmeMoleculeMeta meta = {0};
        ptr = vme_swar_extract_bonds(
            ptr, atoms, row_ptr, col_idx, bond_types, &meta,
            0, 0, max_atoms, max_edges
        );
        if (meta.atom_count > 0) mol_count++;
        
        // Progresso a cada 500k
        if (mol_count % 500000 == 0) {
            printf("Processed %ld molecules...\n", mol_count);
        }
    }

    double elapsed_ms = get_time_ms() - start;
    double seconds = elapsed_ms / 1000.0;

    printf("\nResults (Real-World ChEMBL):\n");
    printf("---------------------------\n");
    printf("Total Molecules: %ld\n", mol_count);
    printf("Total Time:      %.2f ms\n", elapsed_ms);
    printf("Throughput:      %.2f M molecules/s\n", (mol_count / 1000000.0) / seconds);
    printf("                 %.0f molecules/s\n", mol_count / seconds);

    munmap(data, size);
    close(fd);
    free(atoms); free(row_ptr); free(col_idx); free(bond_types);

    return 0;
}
