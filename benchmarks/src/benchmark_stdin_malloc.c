/**
 * Benchmark tool V3 (Baseline): Standard Malloc Processing
 * Uso: cat molecules.txt | ./benchmark_stdin_malloc
 * 
 * Objetivo: Comparar performance contra versão Arena
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>
#include <string.h>

int main() {
    char line[4096];
    int count = 0;
    
    // Sem Arena init
    
    while (fgets(line, sizeof(line), stdin) != NULL) {
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        
        // Parseia SMILES usando alocação padrão (malloc)
        // smiles_parse chama smiles_parse_ex(..., SMILES_PARSE_FULL_VALIDATION)
        SmilesGraph* graph = smiles_parse(line);
        
        if (!graph) {
            printf("ERROR\n");
            count++;
            continue;
        }
        
        // Calcula propriedades
        float logp = smiles_calculate_logp(graph);
        float tpsa = smiles_calculate_tpsa(graph);
        float mw = smiles_calculate_molecular_weight(graph);
        int hbd = smiles_count_hbd(graph);
        int hba = smiles_count_hba(graph);
        
        // Output formato CSV
        printf("%.4f,%.4f,%.4f,%d,%d\n", logp, tpsa, mw, hbd, hba);
        
        // Free completo (graph + arrays internos)
        smiles_graph_free(graph);
        count++;
    }
    
    return 0;
}
