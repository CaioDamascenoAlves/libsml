/**
 * Benchmark tool V2: Lê múltiplos SMILES do stdin (batch mode)
 * Uso: cat molecules.txt | ./benchmark_stdin_batch
 * Output: uma linha por molécula: chembl_id,logp,tpsa,mw,hbd,hba,status
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include <stdio.h>
#include <string.h>

int main() {
    char line[4096];
    int count = 0;
    
    while (fgets(line, sizeof(line), stdin) != NULL) {
        // Remove newline
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        
        // Parseia SMILES
        SmilesGraph* graph = smiles_parse_ex(line, SMILES_PARSE_FULL_VALIDATION); // Usar validação completa
        if (!graph) {
            printf("ERROR\n");
            fflush(stdout);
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
        fflush(stdout);  // Força output imediato
        
        smiles_graph_free(graph);
        count++;
    }
    
    return 0;
}
