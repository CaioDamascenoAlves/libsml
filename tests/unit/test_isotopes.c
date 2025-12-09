/**
 * @file test_isotopes.c
 * @brief Test suite for isotope parsing in SMILES notation
 */

#include <stdio.h>
#include <stdlib.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_GREEN   "\033[0;32m"
#define COLOR_RED     "\033[0;31m"
#define COLOR_RESET   "\033[0m"

void print_result(const char* test_name, int passed) {
    printf("  %s[%s]%s %s\n", 
           passed ? COLOR_GREEN : COLOR_RED,
           passed ? "OK" : "FAIL",
           COLOR_RESET, test_name);
}

void test_carbon13_simple() {
    SmilesGraph* g = smiles_parse("[13C]");
    int passed = (g && g->num_atoms == 1 && g->atoms[0].isotope == 13);
    print_result("Carbon-13 simple", passed);
    if (g) smiles_graph_free(g);
}

void test_deuterium() {
    SmilesGraph* g = smiles_parse("[2H]");
    int passed = (g && g->atoms[0].isotope == 2);
    print_result("Deuterium", passed);
    if (g) smiles_graph_free(g);
}

void test_nitrogen15() {
    SmilesGraph* g = smiles_parse("[15N]");
    int passed = (g && g->atoms[0].isotope == 15);
    print_result("Nitrogen-15", passed);
    if (g) smiles_graph_free(g);
}

void test_carbon13_methane() {
    SmilesGraph* g = smiles_parse("[13C]C");
    int passed = (g && g->num_atoms == 2 && g->atoms[0].isotope == 13 && g->atoms[1].isotope == 0);
    print_result("Carbon-13 methane", passed);
    if (g) smiles_graph_free(g);
}

void test_isotope_with_charge() {
    SmilesGraph* g = smiles_parse("[13C+]");
    int passed = (g && g->atoms[0].isotope == 13 && g->atoms[0].charge == 1);
    print_result("Isotope with charge", passed);
    if (g) smiles_graph_free(g);
}

void test_isotope_with_stereo() {
    SmilesGraph* g = smiles_parse("[13C@@H](N)(C)O");
    int passed = (g && g->atoms[0].isotope == 13 && 
                  g->atoms[0].stereochemistry == SMILES_STEREO_TETRA_CCW);
    print_result("Isotope with stereochemistry", passed);
    if (g) smiles_graph_free(g);
}

void test_no_isotope() {
    SmilesGraph* g = smiles_parse("C");
    int passed = (g && g->atoms[0].isotope == 0);
    print_result("Normal carbon (no isotope)", passed);
    if (g) smiles_graph_free(g);
}

int main() {
    printf("\n========================================\n");
    printf("  Isotope Parsing Tests\n");
    printf("========================================\n\n");
    
    test_carbon13_simple();
    test_deuterium();
    test_nitrogen15();
    test_carbon13_methane();
    test_isotope_with_charge();
    test_isotope_with_stereo();
    test_no_isotope();
    
    printf("\n========================================\n\n");
    return 0;
}
