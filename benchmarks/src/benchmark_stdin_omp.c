/**
 * Benchmark tool V4: OpenMP Parallel Batch Processing
 * Uso: cat molecules.txt | ./benchmark_stdin_omp
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>
#include <string.h>
#include <omp.h>

#define BATCH_SIZE 10000

int main() {
    // Buffer para leitura em blocos
    char* lines[BATCH_SIZE];
    for(int i=0; i<BATCH_SIZE; i++) lines[i] = malloc(4096);
    
    int count = 0;
    int eof = 0;
    
    // Output buffer para evitar race conditions no printf
    char* outputs[BATCH_SIZE];
    for(int i=0; i<BATCH_SIZE; i++) outputs[i] = malloc(256);

    while (!eof) {
        int batch_count = 0;
        
        // Leitura sequencial (IO bound)
        for (int i = 0; i < BATCH_SIZE; i++) {
            if (fgets(lines[i], 4096, stdin) == NULL) {
                eof = 1;
                break;
            }
            lines[i][strcspn(lines[i], "\n")] = 0;
            batch_count++;
        }
        
        if (batch_count == 0) break;

        // Processamento paralelo (CPU bound)
        #pragma omp parallel for schedule(dynamic)
        for (int i = 0; i < batch_count; i++) {
            // Cada thread precisa de sua própria Arena se quisermos usar Arenas,
            // ou malloc padrão. Como malloc é thread-safe e a Arena global não,
            // vamos de malloc aqui para simplicidade da prova de conceito,
            // ou criar uma Arena local na stack se couber.
            
            // Usando malloc padrão do smiles_parse para evitar lock contention na Arena global
            SmilesGraph* graph = smiles_parse(lines[i]);
            
            if (graph) {
                float logp = smiles_calculate_logp(graph);
                float tpsa = smiles_calculate_tpsa(graph);
                float mw = smiles_calculate_molecular_weight(graph);
                int hbd = smiles_count_hbd(graph);
                int hba = smiles_count_hba(graph);
                
                sprintf(outputs[i], "%.4f,%.4f,%.4f,%d,%d\n", logp, tpsa, mw, hbd, hba);
                smiles_graph_free(graph);
            } else {
                sprintf(outputs[i], "ERROR\n");
            }
        }
        
        // Output sequencial
        for (int i = 0; i < batch_count; i++) {
            // printf("%s", outputs[i]); // Comentado para benchmark puro
        }
        
        count += batch_count;
    }
    
    return 0;
}
