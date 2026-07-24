/**
 * Benchmark tool V3: High-Performance Arena Batch Processing
 * Uso: cat molecules.txt | ./benchmark_stdin_batch
 * 
 * Otimizações:
 * - Memory Arena (Zero malloc per molecule)
 * - Batch reset
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>
#include <string.h>

#define ARENA_SIZE (1024 * 1024 * 1024 * 2UL) // 2 GB Arena

int main() {
    char line[4096];
    int count = 0;
    
    // Inicializa Arena gigante
    SmilesArena arena;
    smiles_arena_init(&arena, ARENA_SIZE);
    
    if (!arena.buffer) {
        fprintf(stderr, "Failed to allocate 2GB Arena!\n");
        return 1;
    }
    
    while (fgets(line, sizeof(line), stdin) != NULL) {
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        
        // Reset arena periodically to avoid OOM
        // 2GB can hold millions of molecules, but let's be safe
        if (count % 500000 == 0) {
            smiles_arena_reset(&arena);
        }
        
        // Parseia SMILES usando Arena
        SmilesGraph* graph = smiles_parse_into(line, &arena, SMILES_PARSE_FULL_VALIDATION);
        
        if (!graph) {
            // Em caso de falha, pode ser erro de sintaxe OU arena cheia.
            // Se arena estiver cheia, reseta e tenta de novo.
            if (arena.used > ARENA_SIZE * 0.95) {
                smiles_arena_reset(&arena);
                graph = smiles_parse_into(line, &arena, SMILES_PARSE_FULL_VALIDATION);
            }
            
            if (!graph) {
                printf("ERROR\n");
                count++;
                continue;
            }
        }
        
        // Calcula propriedades
        float logp = smiles_calculate_logp(graph);
        float tpsa = smiles_calculate_tpsa(graph);
        float mw = smiles_calculate_molecular_weight(graph);
        int hbd = smiles_count_hbd(graph);
        int hba = smiles_count_hba(graph);
        
        // Output formato CSV
        // Removido fflush(stdout) para performance máxima (I/O bound)
        printf("%.4f,%.4f,%.4f,%d,%d\n", logp, tpsa, mw, hbd, hba);
        
        // Free auxiliary malloc'd data (rings, etc) but keep arena data
        smiles_graph_free(graph);
        count++;
    }
    
    smiles_arena_destroy(&arena);
    return 0;
}