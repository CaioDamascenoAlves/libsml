/*
 * analyze_failures.c - Analyze why molecules fail valence validation
 *
 * Compiles and runs analysis on Tox21 dataset to identify:
 * 1. Which molecules pass syntax but fail valence
 * 2. Common patterns in failures
 * 3. Statistics on atom types causing failures
 */

#define SMILES_IMPLEMENTATION
#include "include/smiles.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 2048
#define MAX_FAILURES_TO_SHOW 20

typedef struct {
    char smiles[512];
    int num_atoms;
    int expected_valence[100];
    int actual_valence[100];
    SmilesAtomType atom_types[100];
} FailureCase;

int main() {
    FILE* f = fopen("benchmarks/datasets/tox21_smiles.csv", "r");
    if (!f) {
        fprintf(stderr, "Error: Cannot open Tox21 dataset\n");
        return 1;
    }

    char line[MAX_LINE];
    // Skip header
    fgets(line, sizeof(line), f);

    int total = 0;
    int syntax_pass = 0;
    int valence_pass = 0;
    int failures = 0;

    FailureCase failure_cases[MAX_FAILURES_TO_SHOW];
    int num_failures_stored = 0;

    // Statistics by atom type
    int failures_by_atom[256] = {0};
    int total_by_atom[256] = {0};

    printf("Analyzing Tox21 dataset for valence validation failures...\n\n");

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        total++;

        // Extract SMILES (last column)
        char* smiles = strrchr(line, ',');
        if (smiles) {
            smiles++;
        } else {
            smiles = line;
        }

        // Test 1: Syntax only
        SmilesGraph* g_syntax = smiles_parse_ex(smiles, SMILES_PARSE_SYNTAX_ONLY);
        if (!g_syntax) {
            continue; // Failed syntax
        }

        syntax_pass++;

        // Count atom types
        for (int i = 0; i < g_syntax->num_atoms; i++) {
            total_by_atom[g_syntax->atoms[i].type]++;
        }

        // Test 2: With valence validation
        SmilesGraph* g_valence = smiles_parse_ex(smiles, SMILES_PARSE_VALIDATE_VALENCE);
        if (g_valence) {
            valence_pass++;
            smiles_graph_free(g_valence);
        } else {
            // FAILED valence but passed syntax
            failures++;

            // Count which atom types are in failed molecules
            for (int i = 0; i < g_syntax->num_atoms; i++) {
                failures_by_atom[g_syntax->atoms[i].type]++;
            }

            // Store first N failures for detailed analysis
            if (num_failures_stored < MAX_FAILURES_TO_SHOW) {
                FailureCase* fc = &failure_cases[num_failures_stored];
                strncpy(fc->smiles, smiles, 511);
                fc->smiles[511] = '\0';
                fc->num_atoms = g_syntax->num_atoms;

                // Get valence info
                for (int i = 0; i < g_syntax->num_atoms && i < 100; i++) {
                    fc->atom_types[i] = g_syntax->atoms[i].type;

                    // Calculate actual valence
                    int actual = 0;
                    for (int j = g_syntax->row_ptr[i]; j < g_syntax->row_ptr[i+1]; j++) {
                        switch (g_syntax->bond_types[j]) {
                            case SMILES_BOND_SINGLE:   actual += 1; break;
                            case SMILES_BOND_DOUBLE:   actual += 2; break;
                            case SMILES_BOND_TRIPLE:   actual += 3; break;
                            case SMILES_BOND_AROMATIC: actual += 1; break; // Aromatic counts as 1.5 but we use 1 for simplicity
                            default: actual += 1; break;
                        }
                    }
                    actual += g_syntax->atoms[i].hydrogen_count;
                    fc->actual_valence[i] = actual;

                    // Expected valence (from MAX_VALENCE table)
                    static const int MAX_VALENCE[] = {
                        [SMILES_ATOM_C] = 4,
                        [SMILES_ATOM_N] = 3,
                        [SMILES_ATOM_O] = 2,
                        [SMILES_ATOM_S] = 6,
                        [SMILES_ATOM_P] = 5,
                        [SMILES_ATOM_F] = 1,
                        [SMILES_ATOM_Cl] = 1,
                        [SMILES_ATOM_Br] = 1,
                        [SMILES_ATOM_I] = 1,
                    };
                    fc->expected_valence[i] = MAX_VALENCE[fc->atom_types[i]];
                }

                num_failures_stored++;
            }
        }

        smiles_graph_free(g_syntax);

        // Progress indicator
        if (total % 1000 == 0) {
            printf("Processed %d molecules...\r", total);
            fflush(stdout);
        }
    }

    fclose(f);

    // Print summary
    printf("\n");
    printf("======================================================================\n");
    printf("  SUMMARY\n");
    printf("======================================================================");
    printf("\n");
    printf("Total molecules:           %d\n", total);
    printf("Passed syntax parsing:     %d (%.1f%%)\n", syntax_pass, 100.0 * syntax_pass / total);
    printf("Passed valence validation: %d (%.1f%%)\n", valence_pass, 100.0 * valence_pass / total);
    printf("Failed valence validation: %d (%.1f%%)\n", failures, 100.0 * failures / syntax_pass);
    printf("\n");

    // Atom type statistics
    printf("======================================================================\n");
    printf("  FAILURE STATISTICS BY ATOM TYPE\n");
    printf("======================================================================\n");
    printf("\n");
    printf("%-10s %10s %10s %10s\n", "Atom", "Total", "Failures", "Rate");
    printf("----------------------------------------------------------------------");
    printf("\n");

    const char* atom_names[] = {
        [SMILES_ATOM_C] = "C",
        [SMILES_ATOM_N] = "N",
        [SMILES_ATOM_O] = "O",
        [SMILES_ATOM_S] = "S",
        [SMILES_ATOM_P] = "P",
        [SMILES_ATOM_F] = "F",
        [SMILES_ATOM_Cl] = "Cl",
        [SMILES_ATOM_Br] = "Br",
        [SMILES_ATOM_I] = "I",
    };

    for (int i = 0; i < 256; i++) {
        if (total_by_atom[i] > 0) {
            const char* name = (i < 20 && atom_names[i]) ? atom_names[i] : "???";
            double rate = 100.0 * failures_by_atom[i] / total_by_atom[i];
            printf("%-10s %10d %10d %9.1f%%\n", name, total_by_atom[i], failures_by_atom[i], rate);
        }
    }

    // Show example failures
    printf("\n");
    printf("======================================================================\n");
    printf("  EXAMPLE FAILURES (first %d)\n", num_failures_stored);
    printf("======================================================================");
    printf("\n");

    for (int i = 0; i < num_failures_stored; i++) {
        FailureCase* fc = &failure_cases[i];
        printf("\n[%d] SMILES: %s\n", i+1, fc->smiles);
        printf("    Atoms: %d\n", fc->num_atoms);

        // Find which atoms have wrong valence
        for (int j = 0; j < fc->num_atoms && j < 10; j++) {
            if (fc->actual_valence[j] > fc->expected_valence[j]) {
                const char* name = atom_names[fc->atom_types[j]];
                printf("    ❌ Atom %d (%s): expected ≤%d, got %d\n",
                       j, name, fc->expected_valence[j], fc->actual_valence[j]);
            }
        }
    }

    printf("\n");
    return 0;
}
