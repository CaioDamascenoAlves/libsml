/*
 * test_i18n.c - Tests for internationalization and accessibility features
 */

#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

void test_error_messages_english(void) {
    printf("Testing error messages (English)...\n");
    
    const char* msg = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "en");
    assert(strstr(msg, "valence") != NULL);
    
    msg = smiles_strerror(SMILES_ERR_UNCLOSED_RING, "en");
    assert(strstr(msg, "Ring") != NULL || strstr(msg, "ring") != NULL);
    
    msg = smiles_strerror(SMILES_SUCCESS, "en");
    assert(strcmp(msg, "Success") == 0);
    
    printf("[OK] English error messages OK\n");
}

void test_error_messages_portuguese(void) {
    printf("Testing error messages (Portuguese)...\n");
    
    const char* msg = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "pt-BR");
    assert(strstr(msg, "valência") != NULL || strstr(msg, "Átomo") != NULL);
    
    msg = smiles_strerror(SMILES_ERR_UNCLOSED_RING, "pt-BR");
    assert(strstr(msg, "anel") != NULL || strstr(msg, "Anel") != NULL);
    
    msg = smiles_strerror(SMILES_SUCCESS, "pt-BR");
    assert(strcmp(msg, "Sucesso") == 0);
    
    /* Test short form "pt" */
    msg = smiles_strerror(SMILES_ERR_EMPTY_INPUT, "pt");
    assert(strstr(msg, "vazia") != NULL);
    
    printf("[OK] Portuguese error messages OK\n");
}

void test_error_messages_spanish(void) {
    printf("Testing error messages (Spanish)...\n");
    
    const char* msg = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "es");
    assert(strstr(msg, "valencia") != NULL);
    
    msg = smiles_strerror(SMILES_ERR_UNCLOSED_RING, "es");
    assert(strstr(msg, "anillo") != NULL);
    
    msg = smiles_strerror(SMILES_SUCCESS, "es");
    assert(strcmp(msg, "Éxito") == 0);
    
    printf("[OK] Spanish error messages OK\n");
}

void test_error_messages_default(void) {
    printf("Testing error messages (default = English)...\n");
    
    /* NULL should default to English */
    const char* msg = smiles_strerror(SMILES_ERR_INVALID_CHARACTER, NULL);
    assert(strstr(msg, "Invalid") != NULL);
    
    /* Unknown language should default to English */
    msg = smiles_strerror(SMILES_ERR_INVALID_CHARACTER, "fr");
    assert(strstr(msg, "Invalid") != NULL);
    
    printf("[OK] Default language handling OK\n");
}

void test_describe_ethanol_english(void) {
    printf("Testing structure description (Ethanol, English)...\n");
    
    SmilesGraph* graph = smiles_parse("CCO");
    assert(graph != NULL);
    
    char* desc = smiles_describe_structure(graph, "en");
    assert(desc != NULL);
    
    printf("  Description: %s\n", desc);
    assert(strstr(desc, "3 atom") != NULL);
    assert(strstr(desc, "2 carbon") != NULL);
    assert(strstr(desc, "1 oxygen") != NULL);
    assert(strstr(desc, "Linear") != NULL);
    
    smiles_free_string(desc);
    smiles_graph_free(graph);
    
    printf("[OK] English structure description OK\n");
}

void test_describe_ethanol_portuguese(void) {
    printf("Testing structure description (Ethanol, Portuguese)...\n");
    
    SmilesGraph* graph = smiles_parse("CCO");
    assert(graph != NULL);
    
    char* desc = smiles_describe_structure(graph, "pt-BR");
    assert(desc != NULL);
    
    printf("  Descrição: %s\n", desc);
    assert(strstr(desc, "3 átomo") != NULL);
    assert(strstr(desc, "2 carbono") != NULL);
    assert(strstr(desc, "1 oxigênio") != NULL);
    assert(strstr(desc, "linear") != NULL);
    
    smiles_free_string(desc);
    smiles_graph_free(graph);
    
    printf("[OK] Portuguese structure description OK\n");
}

void test_describe_ethanol_spanish(void) {
    printf("Testing structure description (Ethanol, Spanish)...\n");
    
    SmilesGraph* graph = smiles_parse("CCO");
    assert(graph != NULL);
    
    char* desc = smiles_describe_structure(graph, "es");
    assert(desc != NULL);
    
    printf("  Descripción: %s\n", desc);
    assert(strstr(desc, "3 átomo") != NULL);
    assert(strstr(desc, "2 carbono") != NULL);
    assert(strstr(desc, "1 oxígeno") != NULL);
    assert(strstr(desc, "lineal") != NULL);
    
    smiles_free_string(desc);
    smiles_graph_free(graph);
    
    printf("[OK] Spanish structure description OK\n");
}

void test_describe_benzene(void) {
    printf("Testing structure description (Benzene, multilingual)...\n");
    
    SmilesGraph* graph = smiles_parse("c1ccccc1");
    assert(graph != NULL);
    
    /* English */
    char* desc_en = smiles_describe_structure(graph, "en");
    printf("  EN: %s\n", desc_en);
    assert(strstr(desc_en, "6 carbon") != NULL);
    assert(strstr(desc_en, "ring") != NULL);
    smiles_free_string(desc_en);
    
    /* Portuguese */
    char* desc_pt = smiles_describe_structure(graph, "pt-BR");
    printf("  PT: %s\n", desc_pt);
    assert(strstr(desc_pt, "6 carbono") != NULL);
    assert(strstr(desc_pt, "anel") != NULL);
    smiles_free_string(desc_pt);
    
    /* Spanish */
    char* desc_es = smiles_describe_structure(graph, "es");
    printf("  ES: %s\n", desc_es);
    assert(strstr(desc_es, "6 carbono") != NULL);
    assert(strstr(desc_es, "anillo") != NULL);
    smiles_free_string(desc_es);
    
    smiles_graph_free(graph);
    
    printf("[OK] Benzene multilingual description OK\n");
}

void test_describe_branched(void) {
    printf("Testing structure description (Isobutane, branched)...\n");
    
    SmilesGraph* graph = smiles_parse("CC(C)C");
    assert(graph != NULL);
    
    char* desc = smiles_describe_structure(graph, "en");
    assert(desc != NULL);
    
    printf("  Description: %s\n", desc);
    assert(strstr(desc, "4 carbon") != NULL);
    assert(strstr(desc, "Branched") != NULL || strstr(desc, "branch") != NULL);
    
    smiles_free_string(desc);
    smiles_graph_free(graph);
    
    printf("[OK] Branched structure description OK\n");
}

void test_null_handling(void) {
    printf("Testing NULL pointer handling...\n");
    
    /* NULL graph should return NULL */
    char* desc = smiles_describe_structure(NULL, "en");
    assert(desc == NULL);
    
    /* Last error from NULL graph */
    SmilesError err = smiles_get_last_error(NULL);
    assert(err == SMILES_ERR_OUT_OF_MEMORY);
    
    printf("[OK] NULL handling OK\n");
}

int main(void) {
    printf("========================================\n");
    printf("  libsml i18n & a11y Test Suite\n");
    printf("========================================\n\n");
    
    /* Error message tests */
    test_error_messages_english();
    test_error_messages_portuguese();
    test_error_messages_spanish();
    test_error_messages_default();
    
    printf("\n");
    
    /* Structure description tests */
    test_describe_ethanol_english();
    test_describe_ethanol_portuguese();
    test_describe_ethanol_spanish();
    test_describe_benzene();
    test_describe_branched();
    
    printf("\n");
    
    /* Edge cases */
    test_null_handling();
    
    printf("\n========================================\n");
    printf("  All i18n & a11y tests passed!\n");
    printf("========================================\n");
    
    return 0;
}
