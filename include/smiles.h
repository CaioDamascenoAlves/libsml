/*
 * smiles.h - SMILES Parser Library (stb-style header-only)
 * 
 * Author: Caio
 * License: MIT
 * Version: 0.1.0
 * 
 * Usage:
 *   #define SMILES_IMPLEMENTATION
 *   #include "smiles.h"
 * 
 * Features:
 *   - Zero dependencies
 *   - Single header file
 *   - CSR graph representation
 */

#ifndef SMILES_H
#define SMILES_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ===== PUBLIC API ===== */

/* Token Types (DDD: Value Objects do domínio léxico) */
typedef enum {
    SMILES_TOKEN_ATOM_ORGANIC,    /* C, N, O, S, P, etc */
    SMILES_TOKEN_ATOM_BRACKET,    /* [NH4+], [O-], etc */
    SMILES_TOKEN_BOND_SINGLE,     /* - */
    SMILES_TOKEN_BOND_DOUBLE,     /* = */
    SMILES_TOKEN_BOND_TRIPLE,     /* # */
    SMILES_TOKEN_BOND_AROMATIC,   /* : */
    SMILES_TOKEN_BRANCH_OPEN,     /* ( */
    SMILES_TOKEN_BRANCH_CLOSE,    /* ) */
    SMILES_TOKEN_RING_CLOSURE,    /* 1-9, %10-%99 */
    SMILES_TOKEN_EOF,             /* End of input */
    SMILES_TOKEN_ERROR            /* Invalid token */
} SmilesTokenType;

/* Token (DDD: Aggregate Root do domínio léxico) */
typedef struct {
    SmilesTokenType type;
    const char* start;      /* Ponteiro para início do lexema (zero-copy) */
    size_t length;          /* Tamanho do lexema */
    int ring_number;        /* Para RING_CLOSURE: número do anel */
} SmilesToken;

/* Tokenizer State (DDD: Entity) */
typedef struct {
    const char* input;
    size_t pos;
    size_t length;
} SmilesTokenizer;

typedef enum {
    SMILES_ATOM_C,
    SMILES_ATOM_N,
    SMILES_ATOM_O,
    SMILES_ATOM_S,
    SMILES_ATOM_P,
    SMILES_ATOM_UNKNOWN
} SmilesAtomType;

typedef enum {
    SMILES_BOND_SINGLE = 1,
    SMILES_BOND_DOUBLE = 2,
    SMILES_BOND_TRIPLE = 3,
    SMILES_BOND_AROMATIC = 4
} SmilesBondType;

typedef struct {
    SmilesAtomType type;
    int charge;
    int hydrogen_count;
} SmilesAtom;

typedef struct {
    SmilesAtom* atoms;
    int num_atoms;
    
    // CSR (Compressed Sparse Row) format
    int* row_ptr;       // Tamanho: num_atoms + 1
    int* col_indices;   // Tamanho: num_edges
    SmilesBondType* bond_types;
    int num_edges;
} SmilesGraph;

/* Tokenizer API (DDD: Domain Services) */
void smiles_tokenizer_init(SmilesTokenizer* tokenizer, const char* input);
SmilesToken smiles_tokenizer_next(SmilesTokenizer* tokenizer);
SmilesToken smiles_tokenizer_peek(SmilesTokenizer* tokenizer);

/* Core Functions */
SmilesGraph* smiles_parse(const char* smiles_string);
void smiles_graph_free(SmilesGraph* graph);
bool smiles_validate(const char* smiles_string);

/* Utility Functions */
int smiles_atom_count(const SmilesGraph* graph);
int smiles_bond_count(const SmilesGraph* graph);
void smiles_print_graph(const SmilesGraph* graph);

#ifdef __cplusplus
}
#endif

#endif /* SMILES_H */

/* ===== IMPLEMENTATION ===== */
#ifdef SMILES_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* Internal parser state */
typedef struct {
    const char* input;
    size_t pos;
    SmilesGraph* graph;
    int capacity;
} ParserState;

static SmilesAtomType char_to_atom(char c) {
    switch (toupper(c)) {
        case 'C': return SMILES_ATOM_C;
        case 'N': return SMILES_ATOM_N;
        case 'O': return SMILES_ATOM_O;
        case 'S': return SMILES_ATOM_S;
        case 'P': return SMILES_ATOM_P;
        default: return SMILES_ATOM_UNKNOWN;
    }
}

SmilesGraph* smiles_parse(const char* smiles_string) {
    if (!smiles_string || *smiles_string == '\0') {
        return NULL;
    }
    
    // Alocação inicial
    SmilesGraph* graph = (SmilesGraph*)calloc(1, sizeof(SmilesGraph));
    if (!graph) return NULL;
    
    int capacity = 16;
    graph->atoms = (SmilesAtom*)calloc(capacity, sizeof(SmilesAtom));
    graph->num_atoms = 0;
    
    // Parser simples (MVP)
    for (const char* p = smiles_string; *p; p++) {
        if (isalpha(*p)) {
            if (graph->num_atoms >= capacity) {
                capacity *= 2;
                graph->atoms = (SmilesAtom*)realloc(graph->atoms, capacity * sizeof(SmilesAtom));
            }
            
            graph->atoms[graph->num_atoms].type = char_to_atom(*p);
            graph->atoms[graph->num_atoms].charge = 0;
            graph->atoms[graph->num_atoms].hydrogen_count = 0;
            graph->num_atoms++;
        }
    }
    
    return graph;
}

void smiles_graph_free(SmilesGraph* graph) {
    if (!graph) return;
    
    free(graph->atoms);
    free(graph->row_ptr);
    free(graph->col_indices);
    free(graph->bond_types);
    free(graph);
}

bool smiles_validate(const char* smiles_string) {
    SmilesGraph* g = smiles_parse(smiles_string);
    bool valid = (g != NULL && g->num_atoms > 0);
    smiles_graph_free(g);
    return valid;
}

int smiles_atom_count(const SmilesGraph* graph) {
    return graph ? graph->num_atoms : 0;
}

int smiles_bond_count(const SmilesGraph* graph) {
    return graph ? graph->num_edges : 0;
}

void smiles_print_graph(const SmilesGraph* graph) {
    if (!graph) {
        printf("NULL graph\n");
        return;
    }

    printf("SMILES Graph:\n");
    printf("  Atoms: %d\n", graph->num_atoms);
    printf("  Bonds: %d\n", graph->num_edges);

    for (int i = 0; i < graph->num_atoms; i++) {
        const char* symbol = "?";
        switch (graph->atoms[i].type) {
            case SMILES_ATOM_C: symbol = "C"; break;
            case SMILES_ATOM_N: symbol = "N"; break;
            case SMILES_ATOM_O: symbol = "O"; break;
            case SMILES_ATOM_S: symbol = "S"; break;
            case SMILES_ATOM_P: symbol = "P"; break;
            default: break;
        }
        printf("  [%d] %s\n", i, symbol);
    }
}

/* ===== TOKENIZER IMPLEMENTATION (DDD + DFA) ===== */

/* Helper: Check if character is organic atom */
static bool is_organic_atom(char c) {
    return (c == 'C' || c == 'N' || c == 'O' || c == 'S' || c == 'P' ||
            c == 'B' || c == 'F' || c == 'I' ||
            c == 'c' || c == 'n' || c == 'o' || c == 's' || c == 'p' ||
            c == 'b');
}

/* Helper: Check if two-char sequence is multi-char atom */
static bool is_two_char_atom(char c1, char c2) {
    return (c1 == 'C' && c2 == 'l') ||  /* Cl */
           (c1 == 'B' && c2 == 'r');     /* Br */
}

void smiles_tokenizer_init(SmilesTokenizer* tokenizer, const char* input) {
    tokenizer->input = input;
    tokenizer->pos = 0;
    tokenizer->length = strlen(input);
}

SmilesToken smiles_tokenizer_next(SmilesTokenizer* tokenizer) {
    SmilesToken token = {0};

    /* End of input */
    if (tokenizer->pos >= tokenizer->length) {
        token.type = SMILES_TOKEN_EOF;
        return token;
    }

    char current = tokenizer->input[tokenizer->pos];
    token.start = &tokenizer->input[tokenizer->pos];

    /* Bond symbols */
    if (current == '-') {
        token.type = SMILES_TOKEN_BOND_SINGLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == '=') {
        token.type = SMILES_TOKEN_BOND_DOUBLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == '#') {
        token.type = SMILES_TOKEN_BOND_TRIPLE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == ':') {
        token.type = SMILES_TOKEN_BOND_AROMATIC;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Branch symbols */
    if (current == '(') {
        token.type = SMILES_TOKEN_BRANCH_OPEN;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }
    if (current == ')') {
        token.type = SMILES_TOKEN_BRANCH_CLOSE;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Ring closures */
    if (isdigit(current)) {
        token.type = SMILES_TOKEN_RING_CLOSURE;
        token.ring_number = current - '0';
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Ring closures %10-%99 */
    if (current == '%' && tokenizer->pos + 2 < tokenizer->length) {
        char d1 = tokenizer->input[tokenizer->pos + 1];
        char d2 = tokenizer->input[tokenizer->pos + 2];
        if (isdigit(d1) && isdigit(d2)) {
            token.type = SMILES_TOKEN_RING_CLOSURE;
            token.ring_number = (d1 - '0') * 10 + (d2 - '0');
            token.length = 3;
            tokenizer->pos += 3;
            return token;
        }
    }

    /* Multi-character atoms (Cl, Br) */
    if (tokenizer->pos + 1 < tokenizer->length) {
        char next = tokenizer->input[tokenizer->pos + 1];
        if (is_two_char_atom(current, next)) {
            token.type = SMILES_TOKEN_ATOM_ORGANIC;
            token.length = 2;
            tokenizer->pos += 2;
            return token;
        }
    }

    /* Single-character organic atoms */
    if (is_organic_atom(current)) {
        token.type = SMILES_TOKEN_ATOM_ORGANIC;
        token.length = 1;
        tokenizer->pos++;
        return token;
    }

    /* Bracketed atoms [NH4+], [O-] */
    if (current == '[') {
        size_t start_pos = tokenizer->pos;
        tokenizer->pos++;

        /* Scan until closing bracket */
        while (tokenizer->pos < tokenizer->length &&
               tokenizer->input[tokenizer->pos] != ']') {
            tokenizer->pos++;
        }

        if (tokenizer->pos < tokenizer->length) {
            tokenizer->pos++; /* Skip closing ] */
            token.type = SMILES_TOKEN_ATOM_BRACKET;
            token.length = tokenizer->pos - start_pos;
            return token;
        }
    }

    /* Unknown token */
    token.type = SMILES_TOKEN_ERROR;
    token.length = 1;
    tokenizer->pos++;
    return token;
}

SmilesToken smiles_tokenizer_peek(SmilesTokenizer* tokenizer) {
    size_t saved_pos = tokenizer->pos;
    SmilesToken token = smiles_tokenizer_next(tokenizer);
    tokenizer->pos = saved_pos;
    return token;
}

#endif /* SMILES_IMPLEMENTATION */
