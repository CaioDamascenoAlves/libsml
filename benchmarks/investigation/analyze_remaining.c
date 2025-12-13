/*
 * analyze_remaining.c - Analyze remaining 2.3% failures
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    int has_dot;
    int has_stereochem;
    int has_ez_stereo;
    int has_rare_element;
    int has_charged_aromatic;
} FailureCategories;

void categorize(const char* smiles, FailureCategories* cat) {
    if (strchr(smiles, '.')) cat->has_dot++;
    if (strchr(smiles, '@')) cat->has_stereochem++;
    if (strchr(smiles, '/') || strchr(smiles, '\\')) cat->has_ez_stereo++;
    if (strstr(smiles, "Si") || strstr(smiles, "As") || strstr(smiles, "Hg") ||
        strstr(smiles, "Ba") || strstr(smiles, "Cu") || strstr(smiles, "Cr") ||
        strstr(smiles, "[B")) cat->has_rare_element++;
    if (strstr(smiles, "[n+]") || strstr(smiles, "[s+]") ||
        strstr(smiles, "[o+]")) cat->has_charged_aromatic++;
}

int main() {
    FILE* f = fopen("benchmarks/datasets/tox21_smiles.csv", "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open Tox21 dataset\n");
        return 1;
    }

    char line[4096];
    int total = 0, passed = 0, failed = 0;
    FailureCategories categories = {0};

    printf("Analyzing remaining 2.3%% failures...\n\n");
    printf("Sample failures:\n");

    int shown = 0;
    while (fgets(line, sizeof(line), f)) {
        char* smiles_str = strrchr(line, ',');
        if (!smiles_str) continue;
        smiles_str++;

        size_t len = strlen(smiles_str);
        if (len > 0 && smiles_str[len-1] == '\n') {
            smiles_str[len-1] = '\0';
        }

        total++;
        SmilesGraph* g = smiles_parse(smiles_str);

        if (!g) {
            failed++;
            if (shown < 100) {
                printf("[%d] %s\n", failed, smiles_str);
                categorize(smiles_str, &categories);
                shown++;
            } else {
                categorize(smiles_str, &categories);
            }
        } else {
            passed++;
            smiles_graph_free(g);
        }
    }

    fclose(f);

    printf("\n========================================\n");
    printf("SUMMARY\n");
    printf("========================================\n");
    printf("Total:  %d\n", total);
    printf("Passed: %d (%.1f%%)\n", passed, 100.0 * passed / total);
    printf("Failed: %d (%.1f%%)\n", failed, 100.0 * failed / total);

    printf("\n========================================\n");
    printf("FAILURE CATEGORIES\n");
    printf("========================================\n");
    printf("Disconnected components (.):    %d\n", categories.has_dot);
    printf("Stereochemistry (@/@@):         %d\n", categories.has_stereochem);
    printf("E/Z stereochemistry (/\\):       %d\n", categories.has_ez_stereo);
    printf("Rare elements (Si,As,Hg...):    %d\n", categories.has_rare_element);
    printf("Charged aromatics [n+],[s+]:    %d\n", categories.has_charged_aromatic);

    printf("\nNote: Categories may overlap\n");

    return 0;
}
