/*
 * smiles_i18n.h - Internationalization + accessibility module for libsml (stb-style optional header)
 *
 * Author: Caio
 * License: MIT
 *
 * Usage:
 *   #define SMILES_IMPLEMENTATION
 *   #include "smiles.h"
 *   #define SMILES_I18N_IMPLEMENTATION
 *   #include "smiles_i18n.h"
 *
 * Depends on smiles.h (core types: SmilesGraph, SmilesError, etc.)
 *
 * Features:
 *   - Localized error messages (en, pt-BR, es)
 *   - Human-readable molecular structure descriptions for screen readers
 */

#ifndef SMILES_I18N_H
#define SMILES_I18N_H

#include "smiles.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ===== DECLARATIONS (moved from smiles.h) ===== */

/* Error Handling & Internationalization */
/**
 * @brief Get human-readable error message
 * @param error Error code
 * @param lang Language code: "en" (default), "pt-BR", "es"
 * @return Localized error message (static string, do not free)
 */
const char* smiles_strerror(SmilesError error, const char* lang);

/* Accessibility - Semantic Descriptions */
/**
 * @brief Generate human-readable description of molecular structure
 * @note Designed for screen readers and educational purposes
 *
 * @param graph Parsed molecular graph
 * @param lang Language code: "en", "pt-BR", "es"
 * @return Allocated string (caller must free with smiles_free_string)
 *
 * @example
 *   For "c1ccccc1" (benzene):
 *   en: "Aromatic ring with 6 carbon atoms"
 *   pt-BR: "Anel aromático com 6 átomos de carbono"
 *   es: "Anillo aromático con 6 átomos de carbono"
 */
char* smiles_describe_structure(const SmilesGraph* graph, const char* lang);

#ifdef __cplusplus
}
#endif

#ifdef SMILES_I18N_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ===== IMPLEMENTATION (moved from smiles.h) ===== */

/* ===== INTERNATIONALIZATION (i18n) ===== */

/* Error messages in English (default) */
static const char* ERROR_MESSAGES_EN[] = {
    [SMILES_SUCCESS] = "Success",
    [SMILES_ERR_INVALID_CHARACTER] = "Invalid character in SMILES string",
    [SMILES_ERR_UNEXPECTED_EOF] = "Unexpected end of SMILES string",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Malformed bracketed atom specification",
    [SMILES_ERR_INVALID_RING_NUMBER] = "Invalid ring closure number",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Unbalanced parentheses in branch",
    [SMILES_ERR_UNCLOSED_RING] = "Ring closure marker without matching pair",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Ring number used more than twice",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Invalid bond specification",
    [SMILES_ERR_EMPTY_INPUT] = "Empty SMILES string",
    [SMILES_ERR_DUPLICATE_BOND] = "Two bonds between the same pair of atoms",
    [SMILES_ERR_SELF_BOND] = "Ring closure bonds an atom to itself",
    [SMILES_ERR_VALENCE_EXCEEDED] = "Atom exceeds maximum valence",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Invalid stereochemistry annotation",
    [SMILES_ERR_INVALID_AROMATICITY] = "Invalid aromatic ring structure",
    [SMILES_ERR_OUT_OF_MEMORY] = "Memory allocation failed",
    [SMILES_ERR_STACK_OVERFLOW] = "Parser stack overflow"
};

/* Error messages in Portuguese (Brazil) */
static const char* ERROR_MESSAGES_PT_BR[] = {
    [SMILES_SUCCESS] = "Sucesso",
    [SMILES_ERR_INVALID_CHARACTER] = "Caractere inválido na string SMILES",
    [SMILES_ERR_UNEXPECTED_EOF] = "Fim inesperado da string SMILES",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Especificação de átomo entre colchetes malformada",
    [SMILES_ERR_INVALID_RING_NUMBER] = "Número de fechamento de anel inválido",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Parênteses desbalanceados na ramificação",
    [SMILES_ERR_UNCLOSED_RING] = "Marcador de fechamento de anel sem par correspondente",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Número de anel usado mais de duas vezes",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Especificação de ligação inválida",
    [SMILES_ERR_EMPTY_INPUT] = "String SMILES vazia",
    [SMILES_ERR_DUPLICATE_BOND] = "Duas ligações entre o mesmo par de átomos",
    [SMILES_ERR_SELF_BOND] = "Fechamento de anel liga um átomo a si mesmo",
    [SMILES_ERR_VALENCE_EXCEEDED] = "Átomo excede valência máxima permitida",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Anotação de estereoquímica inválida",
    [SMILES_ERR_INVALID_AROMATICITY] = "Estrutura de anel aromático inválida",
    [SMILES_ERR_OUT_OF_MEMORY] = "Falha na alocação de memória",
    [SMILES_ERR_STACK_OVERFLOW] = "Estouro de pilha do parser"
};

/* Error messages in Spanish */
static const char* ERROR_MESSAGES_ES[] = {
    [SMILES_SUCCESS] = "Éxito",
    [SMILES_ERR_INVALID_CHARACTER] = "Carácter inválido en la cadena SMILES",
    [SMILES_ERR_UNEXPECTED_EOF] = "Fin inesperado de la cadena SMILES",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Especificación de átomo entre corchetes malformada",
    [SMILES_ERR_INVALID_RING_NUMBER] = "Número de cierre de anillo inválido",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Paréntesis desbalanceados en la ramificación",
    [SMILES_ERR_UNCLOSED_RING] = "Marcador de cierre de anillo sin par correspondiente",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Número de anillo usado más de dos veces",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Especificación de enlace inválida",
    [SMILES_ERR_EMPTY_INPUT] = "Cadena SMILES vacía",
    [SMILES_ERR_DUPLICATE_BOND] = "Dos enlaces entre el mismo par de átomos",
    [SMILES_ERR_SELF_BOND] = "El cierre de anillo une un átomo consigo mismo",
    [SMILES_ERR_VALENCE_EXCEEDED] = "El átomo excede la valencia máxima permitida",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Anotación de estereoquímica inválida",
    [SMILES_ERR_INVALID_AROMATICITY] = "Estructura de anillo aromático inválida",
    [SMILES_ERR_OUT_OF_MEMORY] = "Fallo en la asignación de memoria",
    [SMILES_ERR_STACK_OVERFLOW] = "Desbordamiento de pila del parser"
};

const char* smiles_strerror(SmilesError error, const char* lang) {
    /* Validate error code range */
    if (error < 0 || error >= 500) {
        return "Unknown error";
    }

    /* Select language */
    if (lang != NULL) {
        if (strcmp(lang, "pt-BR") == 0 || strcmp(lang, "pt") == 0) {
            return ERROR_MESSAGES_PT_BR[error];
        } else if (strcmp(lang, "es") == 0 || strcmp(lang, "es-ES") == 0) {
            return ERROR_MESSAGES_ES[error];
        }
    }

    /* Default to English */
    return ERROR_MESSAGES_EN[error];
}

/* ===== ACCESSIBILITY (a11y) ===== */

/**
 * @brief Count atoms by type for description
 */
static void count_atoms_by_type(const SmilesGraph* graph, int counts[SMILES_ATOM_UNKNOWN + 1]) {
    memset(counts, 0, sizeof(int) * (SMILES_ATOM_UNKNOWN + 1));
    if (graph == NULL || graph->atoms == NULL) return;

    for (int i = 0; i < graph->num_atoms; i++) {
        counts[graph->atoms[i].type]++;
    }
}

/**
 * @brief Detect if graph contains rings using cycle count formula
 */
static int detect_rings(const SmilesGraph* graph) {
    if (graph == NULL || graph->num_atoms == 0) return 0;

    /* Euler's formula for cycle count: R = E - V + 1 (for connected graph) */
    int num_edges_undirected = graph->num_edges / 2; /* CSR stores directed edges */
    int cycle_count = num_edges_undirected - graph->num_atoms + 1;

    return cycle_count > 0 ? cycle_count : 0;
}

/**
 * @brief Detect branches by counting atoms with degree > 2
 */
static int detect_branches(const SmilesGraph* graph) {
    if (graph == NULL || graph->row_ptr == NULL) return 0;

    int branch_points = 0;
    for (int i = 0; i < graph->num_atoms; i++) {
        int degree = graph->row_ptr[i + 1] - graph->row_ptr[i];
        if (degree > 2) {
            branch_points++;
        }
    }
    return branch_points;
}

char* smiles_describe_structure(const SmilesGraph* graph, const char* lang) {
    if (graph == NULL) {
        return NULL;
    }

    /* Allocate buffer for description */
    char* description = (char*)malloc(512);
    if (description == NULL) {
        return NULL;
    }

    int counts[SMILES_ATOM_UNKNOWN + 1];
    count_atoms_by_type(graph, counts);

    int num_rings = detect_rings(graph);
    int num_branches = detect_branches(graph);

    size_t offset = 0;

    /* Select language and generate description */
    if (lang != NULL && (strcmp(lang, "pt-BR") == 0 || strcmp(lang, "pt") == 0)) {
        /* Portuguese */
        offset += snprintf(description + offset, 512 - offset,
            "Molécula com %d átomo%s",
            graph->num_atoms,
            graph->num_atoms > 1 ? "s" : "");

        /* List atom types */
        bool first = true;
        if (counts[SMILES_ATOM_C] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d carbono%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_C],
                counts[SMILES_ATOM_C] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_O] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d oxigênio%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_O],
                counts[SMILES_ATOM_O] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_N] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d nitrogênio%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_N],
                counts[SMILES_ATOM_N] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_S] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d enxofre%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_S],
                counts[SMILES_ATOM_S] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_P] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d fósforo%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_P],
                counts[SMILES_ATOM_P] > 1 ? "s" : "");
            first = false;
        }

        /* Structure type */
        if (num_rings > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Contém %d anel%s",
                num_rings,
                num_rings > 1 ? "éis" : "");
        } else if (num_branches > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Cadeia ramificada com %d ponto%s de ramificação",
                num_branches,
                num_branches > 1 ? "s" : "");
        } else {
            offset += snprintf(description + offset, 512 - offset,
                ". Cadeia linear");
        }

    } else if (lang != NULL && (strcmp(lang, "es") == 0 || strcmp(lang, "es-ES") == 0)) {
        /* Spanish */
        offset += snprintf(description + offset, 512 - offset,
            "Molécula con %d átomo%s",
            graph->num_atoms,
            graph->num_atoms > 1 ? "s" : "");

        /* List atom types */
        bool first = true;
        if (counts[SMILES_ATOM_C] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d carbono%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_C],
                counts[SMILES_ATOM_C] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_O] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d oxígeno%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_O],
                counts[SMILES_ATOM_O] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_N] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d nitrógeno%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_N],
                counts[SMILES_ATOM_N] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_S] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d azufre%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_S],
                counts[SMILES_ATOM_S] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_P] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d fósforo%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_P],
                counts[SMILES_ATOM_P] > 1 ? "s" : "");
            first = false;
        }

        /* Structure type */
        if (num_rings > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Contiene %d anillo%s",
                num_rings,
                num_rings > 1 ? "s" : "");
        } else if (num_branches > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Cadena ramificada con %d punto%s de ramificación",
                num_branches,
                num_branches > 1 ? "s" : "");
        } else {
            offset += snprintf(description + offset, 512 - offset,
                ". Cadena lineal");
        }

    } else {
        /* English (default) */
        offset += snprintf(description + offset, 512 - offset,
            "Molecule with %d atom%s",
            graph->num_atoms,
            graph->num_atoms > 1 ? "s" : "");

        /* List atom types */
        bool first = true;
        if (counts[SMILES_ATOM_C] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d carbon%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_C],
                counts[SMILES_ATOM_C] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_O] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d oxygen%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_O],
                counts[SMILES_ATOM_O] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_N] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d nitrogen%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_N],
                counts[SMILES_ATOM_N] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_S] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d sulfur%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_S],
                counts[SMILES_ATOM_S] > 1 ? "s" : "");
            first = false;
        }
        if (counts[SMILES_ATOM_P] > 0) {
            offset += snprintf(description + offset, 512 - offset,
                "%s %d phosphorus%s",
                first ? ":" : ",",
                counts[SMILES_ATOM_P],
                counts[SMILES_ATOM_P] > 1 ? "s" : "");
            first = false;
        }

        /* Structure type */
        if (num_rings > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Contains %d ring%s",
                num_rings,
                num_rings > 1 ? "s" : "");
        } else if (num_branches > 0) {
            offset += snprintf(description + offset, 512 - offset,
                ". Branched chain with %d branch point%s",
                num_branches,
                num_branches > 1 ? "s" : "");
        } else {
            offset += snprintf(description + offset, 512 - offset,
                ". Linear chain");
        }
    }

    return description;
}

#endif /* SMILES_I18N_IMPLEMENTATION */
#endif /* SMILES_I18N_H */
