/*
 * sample_failures.c - Sample and categorize parsing failures
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <string.h>

int main() {
    FILE* f = fopen("../datasets/tox21_smiles.csv", "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open dataset\n");
        return 1;
    }

    char line[4096];
    int total = 0, passed = 0, failed = 0;
    int sample_count = 0;

    printf("Sampling failures from Tox21 dataset...\n\n");

    while (fgets(line, sizeof(line), f) && sample_count < 50) {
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
            if (sample_count < 50) {
                printf("[%d] FAIL: %s\n", sample_count + 1, smiles_str);

                // Try to identify the issue
                if (strstr(smiles_str, "[N+]")) {
                    printf("    -> Contains charged nitrogen [N+]\n");
                }
                if (strstr(smiles_str, "Cl")) {
                    printf("    -> Contains Chlorine (Cl)\n");
                }
                if (strstr(smiles_str, "Br")) {
                    printf("    -> Contains Bromine (Br)\n");
                }
                if (strstr(smiles_str, "[I]") || strstr(smiles_str, "I)") || strstr(smiles_str, "I,")) {
                    printf("    -> Contains Iodine (I)\n");
                }
                if (strstr(smiles_str, "@@") || strstr(smiles_str, "@")) {
                    printf("    -> Contains stereochemistry (@/@@@)\n");
                }
                if (strstr(smiles_str, "/") || strstr(smiles_str, "\\")) {
                    printf("    -> Contains E/Z stereochemistry (/\\)\n");
                }
                if (strstr(smiles_str, ".")) {
                    printf("    -> Contains disconnected components (.)\n");
                }
                printf("\n");
                sample_count++;
            }
        } else {
            passed++;
            smiles_graph_free(g);
        }
    }

    fclose(f);

    printf("========================================\n");
    printf("Total processed: %d\n", total);
    printf("Passed: %d (%.1f%%)\n", passed, 100.0 * passed / total);
    printf("Failed: %d (%.1f%%)\n", failed, 100.0 * failed / total);
    printf("Failed samples shown: %d\n", sample_count);

    return 0;
}
