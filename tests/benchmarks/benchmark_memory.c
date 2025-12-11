/*
 * Benchmark: Memory Usage Analysis
 * 
 * Purpose: Measure memory consumption per molecule
 * 
 * Metrics:
 * - Peak memory usage (RSS - Resident Set Size)
 * - Memory per molecule (bytes)
 * - Memory per atom (bytes)
 * - Memory per bond (bytes)
 * - Graph structure overhead
 * 
 * Note: Run with valgrind for detailed leak analysis:
 *   valgrind --leak-check=full --show-leak-kinds=all ./benchmark_memory
 */

#define SMILES_IMPLEMENTATION
#include "include/smiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Get current memory usage (RSS) in KB */
static long get_memory_usage_kb() {
    FILE* f = fopen("/proc/self/status", "r");
    if (!f) return -1;
    
    char line[256];
    long rss = -1;
    
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "VmRSS:", 6) == 0) {
            sscanf(line + 6, "%ld", &rss);
            break;
        }
    }
    
    fclose(f);
    return rss;
}

/* Test molecules of different sizes */
typedef struct {
    const char* name;
    const char* smiles;
    int expected_atoms;
    int expected_bonds;
} TestMolecule;

static TestMolecule test_molecules[] = {
    /* Small */
    {"Methane", "C", 1, 0},
    {"Ethane", "CC", 2, 1},
    {"Water", "O", 1, 0},
    
    /* Medium */
    {"Benzene", "c1ccccc1", 6, 6},
    {"Caffeine", "CN1C=NC2=C1C(=O)N(C(=O)N2C)C", 14, 15},
    {"Glucose", "C(C1C(C(C(C(O1)O)O)O)O)O", 12, 12},
    
    /* Large */
    {"Cholesterol", "CC(C)CCCC(C)C1CCC2C1(CCC3C2CC=C4C3(CCC(C4)O)C)C", 27, 28},
    
    /* Linear chain (stress test) */
    {"C10", "CCCCCCCCCC", 10, 9},
    {"C20", "CCCCCCCCCCCCCCCCCCCC", 20, 19},
    {"C50", "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", 50, 49},
    {"C100", "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", 100, 99},
};

static int num_test_molecules = sizeof(test_molecules) / sizeof(test_molecules[0]);

int main() {
    printf("========================================\n");
    printf("  Memory Usage Benchmark\n");
    printf("========================================\n\n");
    
    /* Baseline memory */
    long baseline_kb = get_memory_usage_kb();
    printf("Baseline memory: %ld KB\n\n", baseline_kb);
    
    /* Header */
    printf("%-20s %6s %6s %8s %8s %10s %10s\n",
           "Molecule", "Atoms", "Bonds", "Mem(KB)", "Mem(B)", "B/atom", "B/bond");
    printf("--------------------------------------------------------------------------------\n");
    
    /* Test each molecule */
    long total_memory = 0;
    int total_atoms = 0;
    int total_bonds = 0;
    
    for (int i = 0; i < num_test_molecules; i++) {
        TestMolecule* mol = &test_molecules[i];
        
        long before_kb = get_memory_usage_kb();
        
        /* Parse molecule */
        SmilesGraph* g = smiles_parse(mol->smiles);
        if (!g) {
            printf("%-20s PARSE FAILED\n", mol->name);
            continue;
        }
        
        long after_kb = get_memory_usage_kb();
        long mem_kb = after_kb - before_kb;
        long mem_bytes = mem_kb * 1024;
        
        /* Calculate per-atom and per-bond */
        double bytes_per_atom = g->num_atoms > 0 ? (double)mem_bytes / g->num_atoms : 0;
        double bytes_per_bond = g->num_edges > 0 ? (double)mem_bytes / g->num_edges : 0;
        
        printf("%-20s %6d %6d %8ld %8ld %10.1f %10.1f\n",
               mol->name,
               g->num_atoms,
               g->num_edges,
               mem_kb,
               mem_bytes,
               bytes_per_atom,
               bytes_per_bond);
        
        /* Accumulate stats */
        total_memory += mem_bytes;
        total_atoms += g->num_atoms;
        total_bonds += g->num_edges;
        
        /* Validate structure */
        if (g->num_atoms != mol->expected_atoms) {
            printf("  WARNING: Expected %d atoms, got %d\n",
                   mol->expected_atoms, g->num_atoms);
        }
        
        smiles_graph_free(g);
    }
    
    /* Summary */
    printf("--------------------------------------------------------------------------------\n");
    printf("%-20s %6d %6d %8ld %8ld %10.1f %10.1f\n",
           "TOTAL/AVERAGE",
           total_atoms,
           total_bonds,
           total_memory / 1024,
           total_memory,
           (double)total_memory / total_atoms,
           total_bonds > 0 ? (double)total_memory / total_bonds : 0);
    
    printf("\n========================================\n");
    printf("  Analysis\n");
    printf("========================================\n");
    
    /* Theoretical minimum */
    size_t atom_size = sizeof(SmilesAtom);
    size_t ptr_size = sizeof(int);
    size_t bond_size = sizeof(SmilesBondType);
    
    printf("\nTheoretical sizes:\n");
    printf("  sizeof(SmilesAtom): %zu bytes\n", atom_size);
    printf("  sizeof(int): %zu bytes (CSR indices)\n", ptr_size);
    printf("  sizeof(SmilesBondType): %zu bytes\n", bond_size);
    printf("  sizeof(SmilesGraph): %zu bytes (header)\n", sizeof(SmilesGraph));
    
    printf("\nMemory efficiency:\n");
    double avg_bytes_per_atom = (double)total_memory / total_atoms;
    double theoretical_per_atom = atom_size + 2 * ptr_size + bond_size;
    double overhead_pct = ((avg_bytes_per_atom - theoretical_per_atom) / theoretical_per_atom) * 100.0;
    
    printf("  Theoretical minimum: %.1f bytes/atom\n", theoretical_per_atom);
    printf("  Actual average: %.1f bytes/atom\n", avg_bytes_per_atom);
    printf("  Overhead: %.1f%%\n", overhead_pct);
    
    /* Final memory check */
    long final_kb = get_memory_usage_kb();
    long leaked_kb = final_kb - baseline_kb;

    printf("\nFinal memory: %ld KB\n", final_kb);
    printf("Residual memory: %ld KB\n", leaked_kb);

    /* Note: Residual memory includes system allocator overhead and fragmentation
     * Small residuals (< 500 KB) are normal and don't indicate actual leaks */
    if (leaked_kb > 500) {
        printf("\nWARNING: High residual memory detected!\n");
        printf("This may indicate a memory leak. Run with valgrind for analysis:\n");
        printf("  valgrind --leak-check=full ./benchmark_memory\n");
        return 1;
    } else {
        printf("\nMemory management: OK (residual within expected range)\n");
        if (leaked_kb > 0) {
            printf("Note: %ld KB residual is normal system allocator overhead\n", leaked_kb);
        }
    }

    return 0;
}
