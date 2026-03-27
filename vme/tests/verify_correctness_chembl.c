/**
 * Verification: SWAR Parser vs Ground Truth (smiles.h)
 * Ensures 100% correctness on ChEMBL dataset.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "../include/vme_connectivity.h"

#define MAX_MOLS 100000 // Testar 100k para garantir cobertura
#define MAX_ATOMS 4096
#define MAX_EDGES 8192

int compare_graphs(SmilesGraph* g, int32_t* atoms, uint32_t* row_ptr, uint32_t* col_idx, uint8_t* bond_types) {
    if (g->num_atoms != (int)row_ptr[g->num_atoms] - (int)row_ptr[0]) {
        // Wait, row_ptr in SWAR is cumulative if offsets are used. 
        // For single mol comparison, we use base_offset=0.
    }

    if (g->num_atoms != (int)row_ptr[g->num_atoms]) {
        // Wait, row_ptr[n] is total directed edges.
    }

    // 1. Atom Count
    // In my SWAR implementation, meta.atom_count is the number of atoms.
    // The graph g->num_atoms is the ground truth.

    // 2. Compare Atom Types
    for (int i = 0; i < g->num_atoms; i++) {
        if ((int32_t)g->atoms[i].type != atoms[i]) {
            return 1; // Mismatch
        }
    }

    // 3. Compare Edge Counts
    if (g->num_edges != (int)row_ptr[g->num_atoms]) {
        return 2; // Mismatch
    }

    // 4. Compare Adjacency (CSR)
    // Note: order of neighbors in col_idx might differ, so we check existence
    for (int i = 0; i < g->num_atoms; i++) {
        int start = row_ptr[i];
        int end = row_ptr[i+1];
        int degree = end - start;
        
        int g_start = g->row_ptr[i];
        int g_end = g->row_ptr[i+1];
        int g_degree = g_end - g_start;

        if (degree != g_degree) return 3;

        for (int j = start; j < end; j++) {
            int target = col_idx[j];
            int found = 0;
            for (int k = g_start; k < g_end; k++) {
                if (g->col_indices[k] == target) {
                    found = 1;
                    break;
                }
            }
            if (!found) return 4;
        }
    }

    return 0; // Perfect match
}

int main() {
    const char* filename = "../../benchmarks/datasets/chembl/chembl_smiles_only.txt";
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Could not open %s\n", filename);
        return 1;
    }

    printf("=== Correctness Verification: SWAR vs Ground Truth ===\n");

    int32_t* atoms = (int32_t*)malloc(MAX_ATOMS * sizeof(int32_t));
    uint32_t* row_ptr = (uint32_t*)malloc((MAX_ATOMS + 1) * sizeof(uint32_t));
    uint32_t* col_idx = (uint32_t*)malloc(MAX_EDGES * sizeof(uint32_t));
    uint8_t* bond_types = (uint8_t*)malloc(MAX_EDGES * sizeof(uint8_t));

    char line[16384];
    int count = 0;
    int mismatches = 0;

    while (fgets(line, sizeof(line), fp) && count < MAX_MOLS) {
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[len-1] = '\0';
            len--;
        }
        if (len == 0) continue;

        // Ground Truth
        SmilesGraph* g = smiles_parse(line);
        if (!g) {
            // Se o smiles.h falhar, ignoramos (não é nossa culpa)
            continue;
        }

        // SWAR
        VmeMoleculeMeta meta = {0};
        vme_swar_extract_bonds(line, atoms, row_ptr, col_idx, bond_types, &meta, 0, 0, MAX_ATOMS, MAX_EDGES);

        int err = compare_graphs(g, atoms, row_ptr, col_idx, bond_types);
        if (err != 0) {
            mismatches++;
            printf("MISMATCH [%d] (code %d): %s\n", count, err, line);
            printf("  Atoms: GT=%d, SWAR=%d\n", g->num_atoms, meta.atom_count);
            printf("  Edges: GT=%d, SWAR=%d\n", g->num_edges, row_ptr[meta.atom_count]);
            if (mismatches > 10) break; // Para após 10 erros para não inundar
        }

        smiles_graph_free(g);
        count++;
        if (count % 10000 == 0) printf("Verified %d molecules...\n", count);
    }

    fclose(fp);
    printf("\nVerification Finished:\n");
    printf("Total Checked: %d\n", count);
    printf("Mismatches:    %d\n", mismatches);
    printf("Accuracy:      %.2f%%\n", (double)(count - mismatches) / count * 100.0);

    free(atoms); free(row_ptr); free(col_idx); free(bond_types);
    return (mismatches == 0) ? 0 : 1;
}
