#include <stdio.h>
#include <stdlib.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"

#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_RESET   "\x1b[0m"

static int failures = 0;

void test(const char* smiles, const char* name, bool expected_pass) {
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) {
        printf(ANSI_COLOR_RED "✗ %s: Parse failed\n" ANSI_COLOR_RESET, name);
        failures++;
        return;
    }
    
    LipinskiResult result = smiles_lipinski_rule_of_five(graph);
    
    bool test_passed = (result.passes == expected_pass);
    
    if (test_passed) {
        printf(ANSI_COLOR_GREEN "✓ %s: %s\n" ANSI_COLOR_RESET,
               name, result.passes ? "PASS (drug-like)" : "FAIL (not drug-like)");
    } else {
        printf(ANSI_COLOR_RED "✗ %s: Expected %s, got %s\n" ANSI_COLOR_RESET,
               name, expected_pass ? "PASS" : "FAIL", result.passes ? "PASS" : "FAIL");
        failures++;
    }
    
    printf("    MW=%.1f LogP=%.2f HBD=%d HBA=%d | %s\n",
           result.mw, result.logp, result.hbd, result.hba, result.violation_msg);
    
    smiles_graph_free(graph);
}

int main(void) {
    printf("\n" ANSI_COLOR_YELLOW "=== Lipinski Rule of Five Tests ===" ANSI_COLOR_RESET "\n\n");
    
    printf(ANSI_COLOR_BLUE "--- FDA-Approved Drugs (Should PASS) ---\n" ANSI_COLOR_RESET);
    test("CC(=O)Oc1ccccc1C(=O)O", "Aspirin", true);
    test("CC(C)Cc1ccc(cc1)C(C)C(=O)O", "Ibuprofen", true);
    test("CN1C=NC2=C1C(=O)N(C(=O)N2C)C", "Caffeine", true);
    test("CC(C)NCC(c1ccc(O)c(CO)c1)O", "Salbutamol (albuterol)", true);
    test("CC(=O)Nc1ccc(O)cc1", "Paracetamol (acetaminophen)", true);
    
    printf("\n" ANSI_COLOR_BLUE "--- Simple Drug-like Molecules (Should PASS) ---\n" ANSI_COLOR_RESET);
    test("CO", "Methanol", true);
    test("CCO", "Ethanol", true);
    test("CC(=O)O", "Acetic acid", true);
    test("c1ccccc1O", "Phenol", true);
    test("c1ccccc1N", "Aniline", true);
    
    printf("\n" ANSI_COLOR_BLUE "--- Complex Molecules (May PASS or FAIL) ---\n" ANSI_COLOR_RESET);
    test("COc1ccc2nc(sc2c1)S(=O)(=O)N", "Sulfamethoxazole", true);
    test("CC1(C)SC2C(NC(=O)Cc3ccccc3)C(=O)N2C1C(=O)O", "Penicillin G", true);
    
    printf("\n" ANSI_COLOR_BLUE "--- Large Molecules (Should FAIL with 2+ violations) ---\n" ANSI_COLOR_RESET);
    test("CCCCCCCCCCCCCCCCCC", "Octadecane (C18)", true);  // MW=254, LogP=7.9 (1 violation = PASS)
    test("CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", "Tetracontane (C40)", false);  // MW=563, LogP=17.6 (2 violations = FAIL)
    
    printf("\n" ANSI_COLOR_BLUE "--- Highly Lipophilic (1 violation = PASS) ---\n" ANSI_COLOR_RESET);
    test("c1ccc(cc1)c2ccc(cc2)c3ccc(cc3)c4ccccc4", "Quaterphenyl", true);  // LogP > 5 (1 violation = PASS)
    
    printf("\n" ANSI_COLOR_YELLOW "=== Test Complete ===" ANSI_COLOR_RESET "\n\n");
    
    return failures == 0 ? 0 : 1;
}
