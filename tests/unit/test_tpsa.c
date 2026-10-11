#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"

#define TOLERANCE 5.0f  /* ±5 Ų tolerance */
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_RESET   "\x1b[0m"

int test(const char* smiles, const char* name, float expected_tpsa) {
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) {
        printf(ANSI_COLOR_RED "✗ %s: Parse failed\n" ANSI_COLOR_RESET, name);
        return 0;
    }
    
    float calculated = smiles_calculate_tpsa(graph);
    float error = fabs(calculated - expected_tpsa);
    
    int passed = (error <= TOLERANCE);
    
    if (passed) {
        printf(ANSI_COLOR_GREEN "✓ %s: TPSA=%.2f Ų (exp=%.2f, err=%.2f)\n" ANSI_COLOR_RESET,
               name, calculated, expected_tpsa, error);
    } else {
        printf(ANSI_COLOR_RED "✗ %s: TPSA=%.2f Ų (exp=%.2f, err=%.2f) FAILED\n" ANSI_COLOR_RESET,
               name, calculated, expected_tpsa, error);
    }
    
    smiles_graph_free(graph);
    return passed;
}

int main(void) {
    printf("\n" ANSI_COLOR_YELLOW "=== TPSA Calculation Tests ===" ANSI_COLOR_RESET "\n\n");
    
    int total = 0, passed = 0;
    
    /* Simple alcohols */
    passed += test("CO", "Methanol", 20.23f); total++;
    passed += test("CCO", "Ethanol", 20.23f); total++;
    passed += test("CCCO", "Propanol", 20.23f); total++;
    
    /* Carboxylic acids */
    passed += test("C(=O)O", "Formic acid", 37.30f); total++;
    passed += test("CC(=O)O", "Acetic acid", 37.30f); total++;
    
    /* Carbonyls */
    passed += test("CC(=O)C", "Acetone", 17.07f); total++;
    
    /* Amines */
    passed += test("CN", "Methylamine", 26.02f); total++;
    passed += test("CCN", "Ethylamine", 26.02f); total++;
    
    /* Aromatics */
    passed += test("c1ccccc1O", "Phenol", 20.23f); total++;
    passed += test("c1ccccc1N", "Aniline", 26.02f); total++;
    
    /* Drug molecules */
    passed += test("CC(=O)Oc1ccccc1C(=O)O", "Aspirin", 63.60f); total++;
    passed += test("CN1C=NC2=C1C(=O)N(C(=O)N2C)C", "Caffeine", 58.44f); total++;
    passed += test("CC(C)Cc1ccc(cc1)C(C)C(=O)O", "Ibuprofen", 37.30f); total++;
    
    /* Heterocycles */
    passed += test("c1ncccc1", "Pyridine", 12.89f); total++;
    passed += test("c1cnccn1", "Pyrimidine", 25.78f); total++;
    
    printf("\n" ANSI_COLOR_YELLOW "Summary: %d/%d tests passed (%.1f%%)" ANSI_COLOR_RESET "\n",
           passed, total, (float)passed/total*100);
    
    return (passed == total) ? 0 : 1;
}
