/**
 * @file debug_parser_verbose.c
 * @brief Verbose parser debug for naphthalene
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Inject verbose logging into parser
#define PARSER_DEBUG 1

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_CYAN    "\033[0;36m"
#define COLOR_RESET   "\033[0m"

// We need to modify the parser to add debug prints
// Since we can't modify include/smiles.h directly, let's test valence manually

void test_valence_naphthalene() {
    printf("\n%s=== Testing Valence for Naphthalene Pattern ===%s\n", COLOR_CYAN, COLOR_RESET);
    
    // Simulate the problematic atom (atom 9 in c1ccc2ccccc2c1)
    // This atom should have:
    // - 1 bond to previous atom (c8)
    // - 1 bond closing ring 2 (to atom 4)
    // - 1 bond to next atom (c10)
    // Total: 3 bonds = valence 3 (for aromatic carbon)
    
    printf("Atom 9 (c) connections:\n");
    printf("  Bond 1: c8 -> c9 (aromatic, valence += 2)\n");
    printf("  Bond 2: c9 -> c4 (ring 2 closes, aromatic, valence += 2)\n");
    printf("  Bond 3: c9 -> c10 (aromatic, valence += 2)\n");
    printf("  Total valence: 2 + 2 + 2 = 6\n");
    printf("  MAX_VALENCE_AROMATIC[C] = 4\n");
    printf("  %sVALENCE EXCEEDED!%s\n\n", COLOR_RED, COLOR_RESET);
    
    printf("This is the bug! Aromatic bonds count as 2 in valence check,\n");
    printf("but they should count as ~1.5 (or we should allow higher valence)\n\n");
}

int main() {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║  NAPHTHALENE PARSER VALENCE DEBUG                      ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");
    
    test_valence_naphthalene();
    
    // Now test actual parsing
    printf("%s=== Actual Parse Test ===%s\n", COLOR_CYAN, COLOR_RESET);
    
    const char* smiles = "c1ccc2ccccc2c1";
    printf("SMILES: %s\n", smiles);
    
    SmilesGraph* g = smiles_parse(smiles);
    
    if (!g) {
        printf("%s[FAIL]%s Parse returned NULL\n", COLOR_RED, COLOR_RESET);
        printf("Root cause: Valence check fails for fused aromatic atoms\n");
        printf("Solution: Adjust MAX_VALENCE_AROMATIC[C] from 4 to 6\n");
    } else {
        printf("%s[OK]%s Parse successful!\n", COLOR_GREEN, COLOR_RESET);
        smiles_graph_free(g);
    }
    
    printf("\n");
    return 0;
}
