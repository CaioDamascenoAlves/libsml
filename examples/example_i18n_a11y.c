/*
 * example_i18n_a11y.c - Demonstration of internationalization and accessibility features
 * 
 * Compile: gcc -std=c99 -o example example_i18n_a11y.c
 * Usage: ./example
 */

#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "../include/smiles_i18n.h"
#include <stdio.h>
#include <locale.h>

void demonstrate_error_messages() {
    printf("=== Error Messages in Multiple Languages ===\n\n");
    
    SmilesError err = SMILES_ERR_VALENCE_EXCEEDED;
    
    printf("English:    %s\n", smiles_strerror(err, "en"));
    printf("Português:  %s\n", smiles_strerror(err, "pt-BR"));
    printf("Español:    %s\n\n", smiles_strerror(err, "es"));
}

void demonstrate_accessibility() {
    printf("=== Accessibility: Semantic Descriptions for Screen Readers ===\n\n");
    
    const char* molecules[] = {
        "CCO",       /* Ethanol */
        "c1ccccc1",  /* Benzene */
        "CC(C)C",    /* Isobutane */
        "CCCCCC"     /* Hexane */
    };
    
    const char* names[] = {
        "Ethanol",
        "Benzene",
        "Isobutane",
        "Hexane"
    };
    
    for (int i = 0; i < 4; i++) {
        printf("Molecule: %s (%s)\n", names[i], molecules[i]);
        
        SmilesGraph* graph = smiles_parse(molecules[i]);
        if (graph == NULL) {
            printf("  Error parsing molecule\n");
            continue;
        }
        
        /* Instead of reading "c1ccccc1" character by character,
         * screen readers will hear meaningful descriptions */
        
        char* desc_en = smiles_describe_structure(graph, "en");
        printf("  EN: %s\n", desc_en);
        smiles_free_string(desc_en);
        
        char* desc_pt = smiles_describe_structure(graph, "pt-BR");
        printf("  PT: %s\n", desc_pt);
        smiles_free_string(desc_pt);
        
        char* desc_es = smiles_describe_structure(graph, "es");
        printf("  ES: %s\n\n", desc_es);
        smiles_free_string(desc_es);
        
        smiles_graph_free(graph);
    }
}

void demonstrate_educational_use() {
    printf("=== Educational Use: Portuguese Messages for Brazilian Students ===\n\n");
    
    /* Simulate a student making a mistake */
    printf("Student types: \"C(C)(C)(C)(C)(C)\" (carbon with 6 neighbors - invalid!)\n\n");
    
    SmilesGraph* graph = smiles_parse("C(C)(C)(C)(C)(C)");
    
    if (graph == NULL) {
        /* Get the error in Portuguese for Brazilian students */
        SmilesError err = SMILES_ERR_VALENCE_EXCEEDED;
        printf("ERRO (pt-BR): %s\n", smiles_strerror(err, "pt-BR"));
        printf("   Explicação: O carbono só pode fazer 4 ligações!\n\n");
    }
    
    /* Now show the correct version */
    printf("Correct version: \"CC(C)(C)C\" (isobutane)\n\n");
    graph = smiles_parse("CC(C)(C)C");
    
    if (graph) {
        char* desc = smiles_describe_structure(graph, "pt-BR");
        printf("OK: %s\n\n", desc);
        smiles_free_string(desc);
        smiles_graph_free(graph);
    }
}

int main() {
    /* Set UTF-8 locale for proper display of special characters */
    setlocale(LC_ALL, "");
    
    printf("\n╔════════════════════════════════════════════════════════════╗\n");
    printf("║  libsml - Internationalization & Accessibility Demo      ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    demonstrate_error_messages();
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
    
    demonstrate_accessibility();
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
    
    demonstrate_educational_use();
    
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  Key Benefits:                                            ║\n");
    printf("║  * Non-English speakers can use the library              ║\n");
    printf("║  * Visually impaired scientists can understand molecules ║\n");
    printf("║  * Teachers can use it in Brazilian/Spanish schools      ║\n");
    printf("║  * Zero dependencies - still pure C99!                   ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    return 0;
}
