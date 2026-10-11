/* test_logp.c - LogP calculation tests */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"

#define COL_GREEN "\033[0;32m"
#define COL_RED "\033[0;31m"
#define COL_BLUE "\033[0;34m"
#define COL_RESET "\033[0m"

static int passed = 0, failed = 0;

void test(const char* name, const char* smiles, float exp, float tol) {
    SmilesGraph* g = smiles_parse(smiles);
    float calc = smiles_calculate_logp(g);
    float err = fabsf(calc - exp);
    if (err <= tol) {
        printf(COL_GREEN "✓" COL_RESET " %s: %.2f (exp %.2f, err %.2f)\n", name, calc, exp, err);
        passed++;
    } else {
        printf(COL_RED "✗" COL_RESET " %s: %.2f (exp %.2f, err %.2f)\n", name, calc, exp, err);
        failed++;
    }
    smiles_graph_free(g);
}

int main(void) {
    printf(COL_BLUE "=== LogP Tests (r²=0.80) ===" COL_RESET "\n\n");
    
    test("Methanol", "CO", -0.74, 0.6);
    test("Ethanol", "CCO", -0.31, 0.6);
    test("Propanol", "CCCO", 0.25, 0.6);
    test("Butanol", "CCCCO", 0.88, 0.6);
    test("Benzene", "c1ccccc1", 2.13, 0.6);
    test("Toluene", "Cc1ccccc1", 2.73, 0.6);
    test("Phenol", "c1ccc(O)cc1", 1.46, 0.6);
    test("Formic acid", "C(=O)O", -0.54, 0.6);
    test("Acetic acid", "CC(=O)O", -0.17, 0.6);
    test("Propanal", "CCC=O", 0.59, 0.6);
    test("Aspirin", "CC(=O)Oc1ccccc1C(=O)O", 1.19, 0.6);
    test("Caffeine", "CN1C=NC2=C1C(=O)N(C(=O)N2C)C", -0.07, 0.6);
    test("Ibuprofen", "CC(C)Cc1ccc(cc1)C(C)C(=O)O", 3.97, 0.6);
    
    printf("\n" COL_BLUE "Summary:" COL_RESET " %d passed, %d failed (%.0f%%)\n", 
           passed, failed, 100.0*passed/(passed+failed));
    return failed;
}
