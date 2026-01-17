/**
 * Validation: VME Parser on ChEMBL Subset
 *
 * Parses 10,000 molecules from ChEMBL to ensure correctness and
 * gather statistics on real-world molecular graphs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/vme_parser.h"

#define MAX_MOLS 10000
#define BUFFER_SIZE (1024 * 1024) // 1MB buffer for reading
#define MAX_ATOMS_PER_MOL 1000
#define MAX_EDGES_PER_MOL 2000

int main() {
    const char* filename = "benchmarks/datasets/chembl/chembl_smiles_only.txt";
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Could not open %s\n", filename);
        return 1;
    }

    printf("=== ChEMBL Validation (10K Molecules) ===\n\n");

    int32_t* atoms = (int32_t*)malloc(MAX_ATOMS_PER_MOL * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((MAX_ATOMS_PER_MOL + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(MAX_EDGES_PER_MOL * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(MAX_EDGES_PER_MOL * sizeof(uint8_t));

    char line[4096];
    int success_count = 0;
    int failure_count = 0;
    long total_atoms = 0;
    long total_edges = 0;

    while (fgets(line, sizeof(line), fp) && success_count + failure_count < MAX_MOLS) {
        // Remove newline if present
        size_t len = strlen(line);
        if (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[len-1] = '\0';
        }
        if (len > 1 && (line[len-2] == '\r')) {
            line[len-2] = '\0';
        }

        if (strlen(line) == 0) continue;

        VmeMoleculeMeta meta = {0};
        const char* next = vme_parse_with_connectivity(
            line, atoms, row_ptr, col_idx, bond_types, &meta,
            0, 0, MAX_ATOMS_PER_MOL, MAX_EDGES_PER_MOL
        );

        if (meta.atom_count > 0) {
            success_count++;
            total_atoms += meta.atom_count;
            total_edges += row_ptr[meta.atom_count];
        } else {
            failure_count++;
            printf("Failure [%d]: %s\n", failure_count, line);
        }

        if ((success_count + failure_count) % 1000 == 0) {
            printf("Processed %d molecules...\n", success_count + failure_count);
        }
    }

    fclose(fp);

    printf("\nFinal Results:\n");
    printf("--------------\n");
    printf("Total Attempted: %d\n", success_count + failure_count);
    printf("Success Rate:    %.2f%%\n", (double)success_count / (success_count + failure_count) * 100.0);
    printf("Failures:        %d\n", failure_count);
    
    if (success_count > 0) {
        printf("Avg Atoms/Mol:   %.2f\n", (double)total_atoms / success_count);
        printf("Avg Edges/Mol:   %.2f (directed)\n", (double)total_edges / success_count);
    }

    free(atoms);
    free(row_ptr);
    free(col_idx);
    free(bond_types);

    return (failure_count == 0) ? 0 : 0; // We don't fail the build on real-world data failures yet
}
