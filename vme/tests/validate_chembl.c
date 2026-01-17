#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/vme_connectivity.h"

#define MAX_MOLS 10000 
#define MAX_ATOMS_PER_MOL 4096 
#define MAX_EDGES_PER_MOL 8192

int main() {
    const char* filename = "../../benchmarks/datasets/chembl/chembl_smiles_only.txt";
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Could not open %s\n", filename);
        return 1;
    }

    printf("=== ChEMBL SWAR Validation ===\n\n");

    int32_t* atoms = (int32_t*)malloc(MAX_ATOMS_PER_MOL * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((MAX_ATOMS_PER_MOL + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(MAX_EDGES_PER_MOL * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(MAX_EDGES_PER_MOL * sizeof(uint8_t));

    char line[16384]; 
    int success_count = 0;
    int failure_count = 0;

    while (fgets(line, sizeof(line), fp) && success_count + failure_count < MAX_MOLS) {
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[len-1] = '\0';
            len--;
        }
        
        if (len == 0) continue;

        // Zero buffers to avoid contamination
        memset(atoms, 0, MAX_ATOMS_PER_MOL * sizeof(int32_t));
        memset(row_ptr, 0, (MAX_ATOMS_PER_MOL + 1) * sizeof(uint32_t));
        memset(col_idx, 0, MAX_EDGES_PER_MOL * sizeof(uint32_t));
        memset(bond_types, 0, MAX_EDGES_PER_MOL * sizeof(uint8_t));

        VmeMoleculeMeta meta = {0};

        const char* next = vme_swar_extract_bonds(
            line, atoms, row_ptr, col_idx, bond_types, &meta,
            0, 0, MAX_ATOMS_PER_MOL, MAX_EDGES_PER_MOL
        );

        // Success if we got atoms (next can be NULL at EOF)
        if (meta.atom_count > 0) {
            success_count++;
        } else {
            failure_count++;
            printf("CRASH/FAIL [%d]: %s (next=%p, atoms=%d, len=%zu)\n",
                   success_count + failure_count, line, (void*)next, meta.atom_count, len);
            // Continue instead of breaking to see if more failures occur
            if (failure_count >= 10) break;  // Stop after 10 failures
        }

        if ((success_count + failure_count) % 100000 == 0) {
            printf("Processed %d molecules...\n", success_count + failure_count);
        }
    }

    fclose(fp);

    printf("\nFinal Results:\n");
    printf("--------------\n");
    printf("Total Attempted: %d\n", success_count + failure_count);
    printf("Success Rate:    %.2f%%\n", (double)success_count / (success_count + failure_count) * 100.0);
    printf("Failures:        %d\n", failure_count);

    free(atoms);
    free(row_ptr);
    free(col_idx);
    free(bond_types);

    return 0;
}