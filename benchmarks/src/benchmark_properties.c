/**
 * @file benchmark_properties.c
 * @brief Benchmark program to calculate molecular properties using libsml
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_LINE 1024
#define MAX_SMILES 512

typedef struct {
    char smiles[MAX_SMILES];
    char name[256];
    float logp;
    float tpsa;
    float mw;
    int hbd;
    int hba;
    bool valid;
} MoleculeProperties;

bool parse_csv_line(const char* line, char* smiles, char* name) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
        return false;
    }

    int i = 0;
    while (line[i] && line[i] != ',' && line[i] != '\n' && i < MAX_SMILES - 1) {
        smiles[i] = line[i];
        i++;
    }
    smiles[i] = '\0';

    if (line[i] != ',') return false;
    i++;

    int j = 0;
    while (line[i] && line[i] != ',' && line[i] != '\n' && j < 255) {
        name[j] = line[i];
        i++;
        j++;
    }
    name[j] = '\0';

    return strlen(smiles) > 0;
}

MoleculeProperties calculate_properties(const char* smiles, const char* name) {
    MoleculeProperties props;
    memset(&props, 0, sizeof(MoleculeProperties));
    strncpy(props.smiles, smiles, MAX_SMILES - 1);
    strncpy(props.name, name, 255);
    props.valid = false;

    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph || graph->last_error != SMILES_SUCCESS) {
        if (graph) smiles_graph_free(graph);
        return props;
    }

    props.logp = smiles_calculate_logp(graph);
    props.tpsa = smiles_calculate_tpsa(graph);
    props.mw = smiles_calculate_molecular_weight(graph);
    props.hbd = smiles_count_hbd(graph);
    props.hba = smiles_count_hba(graph);
    props.valid = true;

    smiles_graph_free(graph);
    return props;
}

void print_csv_header() {
    printf("smiles,name,logp,tpsa,mw,hbd,hba\n");
}

void print_csv_row(const MoleculeProperties* props) {
    if (!props->valid) {
        printf("%s,%s,,,,,\n", props->smiles, props->name);
        return;
    }

    printf("%s,%s,%.4f,%.2f,%.2f,%d,%d\n",
           props->smiles, props->name,
           props->logp, props->tpsa, props->mw,
           props->hbd, props->hba);
}

int main(int argc, char** argv) {
    char line[MAX_LINE];
    char smiles[MAX_SMILES];
    char name[256];
    int count = 0, success = 0, failed = 0;

    FILE* input = stdin;
    if (argc > 1) {
        input = fopen(argv[1], "r");
        if (!input) {
            fprintf(stderr, "Error: Cannot open file '%s'\n", argv[1]);
            return 1;
        }
    }

    print_csv_header();

    while (fgets(line, MAX_LINE, input)) {
        if (!parse_csv_line(line, smiles, name)) continue;
        count++;

        MoleculeProperties props = calculate_properties(smiles, name);
        print_csv_row(&props);

        if (props.valid) success++;
        else {
            failed++;
            fprintf(stderr, "Warning: Failed to process '%s' (%s)\n", name, smiles);
        }
    }

    if (input != stdin) fclose(input);

    fprintf(stderr, "\n====================================\n");
    fprintf(stderr, "Benchmark Summary\n");
    fprintf(stderr, "====================================\n");
    fprintf(stderr, "Total molecules: %d\n", count);
    fprintf(stderr, "Successful: %d (%.1f%%)\n", success,
            count > 0 ? 100.0 * success / count : 0.0);
    fprintf(stderr, "Failed: %d (%.1f%%)\n", failed,
            count > 0 ? 100.0 * failed / count : 0.0);
    fprintf(stderr, "====================================\n");

    return failed > 0 ? 1 : 0;
}
