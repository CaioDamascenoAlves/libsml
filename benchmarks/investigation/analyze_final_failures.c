/*
 * analyze_final_failures.c - Analyze remaining 0.8% failures (62 molecules)
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    int has_dot;
    int has_stereochem;
    int has_ez_stereo;
    int has_exotic_metal;
    int has_rare_element;
    int has_charged_aromatic;
    int has_percent;
    int has_complex_bracket;
} FailureCategories;

typedef struct {
    char name[8];
    int count;
} ElementCount;

ElementCount elements[100];
int element_count = 0;

void extract_elements(const char* smiles) {
    const char* p = smiles;
    while (*p) {
        if (*p == '[') {
            p++;
            char elem[8] = {0};
            int idx = 0;

            // Skip isotope numbers
            while (isdigit(*p)) p++;

            // Extract element symbol (1-2 letters)
            if (isupper(*p) || islower(*p)) {
                elem[idx++] = toupper(*p++);
                if (islower(*p)) {
                    elem[idx++] = *p++;
                }

                // Check if we've seen this element
                int found = 0;
                for (int i = 0; i < element_count; i++) {
                    if (strcmp(elements[i].name, elem) == 0) {
                        elements[i].count++;
                        found = 1;
                        break;
                    }
                }
                if (!found && element_count < 100) {
                    strcpy(elements[element_count].name, elem);
                    elements[element_count].count = 1;
                    element_count++;
                }
            }
        }
        p++;
    }
}

void categorize(const char* smiles, FailureCategories* cat) {
    if (strchr(smiles, '.')) cat->has_dot++;
    if (strchr(smiles, '@')) cat->has_stereochem++;
    if (strchr(smiles, '/') || strchr(smiles, '\\')) cat->has_ez_stereo++;
    if (strchr(smiles, '%')) cat->has_percent++;

    // Exotic metals
    if (strstr(smiles, "[Pt") || strstr(smiles, "[Pd") || strstr(smiles, "[Ni") ||
        strstr(smiles, "[Cr") || strstr(smiles, "[Ti") || strstr(smiles, "[V") ||
        strstr(smiles, "[Mo") || strstr(smiles, "[Nd") || strstr(smiles, "[Yb") ||
        strstr(smiles, "[Fe") || strstr(smiles, "[Co") || strstr(smiles, "[Cu") ||
        strstr(smiles, "[Mn") || strstr(smiles, "[Cd") || strstr(smiles, "[Ag") ||
        strstr(smiles, "[Au") || strstr(smiles, "[W") || strstr(smiles, "[Ru")) {
        cat->has_exotic_metal++;
    }

    // Rare elements
    if (strstr(smiles, "[Ba") || strstr(smiles, "[Ga") || strstr(smiles, "[Ge") ||
        strstr(smiles, "[Sb") || strstr(smiles, "[Te") || strstr(smiles, "[Bi")) {
        cat->has_rare_element++;
    }

    // Charged aromatics
    if (strstr(smiles, "[n+]") || strstr(smiles, "[s+]") ||
        strstr(smiles, "[o+]") || strstr(smiles, "[nH+]")) {
        cat->has_charged_aromatic++;
    }

    extract_elements(smiles);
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

    char failures[100][512];
    int failure_count = 0;

    printf("Analyzing remaining 0.8%% failures (target: 62 molecules)...\n\n");
    printf("========================================\n");
    printf("FAILED MOLECULES:\n");
    printf("========================================\n");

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
            printf("[%d] %s\n", failed, smiles_str);
            categorize(smiles_str, &categories);

            if (failure_count < 100) {
                strncpy(failures[failure_count], smiles_str, 511);
                failures[failure_count][511] = '\0';
                failure_count++;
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
    printf("Percent ring closures (%%):      %d\n", categories.has_percent);
    printf("Exotic transition metals:       %d\n", categories.has_exotic_metal);
    printf("Other rare elements:            %d\n", categories.has_rare_element);
    printf("Charged aromatics [n+],[s+]:    %d\n", categories.has_charged_aromatic);

    printf("\n========================================\n");
    printf("MISSING ELEMENTS (in brackets)\n");
    printf("========================================\n");

    // Sort by count descending
    for (int i = 0; i < element_count - 1; i++) {
        for (int j = i + 1; j < element_count; j++) {
            if (elements[j].count > elements[i].count) {
                ElementCount temp = elements[i];
                elements[i] = elements[j];
                elements[j] = temp;
            }
        }
    }

    for (int i = 0; i < element_count; i++) {
        printf("%-4s : %d occurrences\n", elements[i].name, elements[i].count);
    }

    printf("\nNote: Categories may overlap\n");

    return 0;
}
