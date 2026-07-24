/**
 * Benchmark tool: Calcula propriedades ADME para SMILES via stdin
 * Uso: echo "CC(=O)Oc1ccccc1C(=O)O" | ./benchmark_stdin
 * Output: logp,tpsa,mw,hbd,hba
 */

#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../include/smiles_properties.h"
#include <stdio.h>
#include <string.h>

int main() {
    char smiles_str[4096];
    
    // Lê SMILES do stdin
    if (fgets(smiles_str, sizeof(smiles_str), stdin) == NULL) {
        printf("ERROR\n");
        return 1;
    }
    
    // Remove newline
    size_t len = strlen(smiles_str);
    if (len > 0 && smiles_str[len-1] == '\n') {
        smiles_str[len-1] = '\0';
    }
    
    // Parseia
    SmilesGraph* graph = smiles_parse(smiles_str);
    if (!graph) {
        printf("ERROR\n");
        return 1;
    }
    
    // Calcula propriedades
    float logp = smiles_calculate_logp(graph);
    float tpsa = smiles_calculate_tpsa(graph);
    float mw = smiles_calculate_molecular_weight(graph);
    int hbd = smiles_count_hbd(graph);
    int hba = smiles_count_hba(graph);
    
    // Output formato CSV
    printf("%.4f,%.4f,%.4f,%d,%d\n", logp, tpsa, mw, hbd, hba);
    
    smiles_graph_free(graph);
    return 0;
}
