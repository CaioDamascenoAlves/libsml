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

/* Canonicalization (Morgan Algorithm) */
char* smiles_canonicalize(const char* smiles_string);
void smiles_free_string(char* str);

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

/* Edge list for dynamic construction */
typedef struct {
    int from;
    int to;
    SmilesBondType bond_type;
} Edge;

/* Ring closure tracking */
typedef struct {
    int atom_idx;
    SmilesBondType bond_type;
} RingClosure;

/* Parser state (DDD: Aggregate) */
typedef struct {
    SmilesAtom* atoms;
    int* current_valence;
    int num_atoms;
    int atom_capacity;

    Edge* edges;
    int num_edges;
    int edge_capacity;

    int* branch_stack;      /* Stack of atom indices for branches */
    int branch_sp;          /* Stack pointer */
    int branch_capacity;

    RingClosure rings[100]; /* Ring closures by number */
    int last_atom;          /* Last atom added */
} ParserState;

/* Lookup table for atom type conversion (optimization) */
static const SmilesAtomType ATOM_LOOKUP[256] = {
    [0 ... 255] = SMILES_ATOM_UNKNOWN,
    ['C'] = SMILES_ATOM_C, ['c'] = SMILES_ATOM_C,
    ['N'] = SMILES_ATOM_N, ['n'] = SMILES_ATOM_N,
    ['O'] = SMILES_ATOM_O, ['o'] = SMILES_ATOM_O,
    ['S'] = SMILES_ATOM_S, ['s'] = SMILES_ATOM_S,
    ['P'] = SMILES_ATOM_P, ['p'] = SMILES_ATOM_P,
    ['B'] = SMILES_ATOM_UNKNOWN, ['b'] = SMILES_ATOM_UNKNOWN,
    ['F'] = SMILES_ATOM_UNKNOWN, ['I'] = SMILES_ATOM_UNKNOWN
};

/* Lookup table for maximum valence (simplified) */
static const int MAX_VALENCE[] = {
    [SMILES_ATOM_C] = 4,
    [SMILES_ATOM_N] = 3,
    [SMILES_ATOM_O] = 2,
    [SMILES_ATOM_S] = 6,
    [SMILES_ATOM_P] = 5,
    [SMILES_ATOM_UNKNOWN] = 255 /* No check for unknown */
};

/* Lookup table for organic atoms (optimization) */
static const unsigned char IS_ORGANIC[256] = {
    ['C'] = 1, ['c'] = 1,
    ['N'] = 1, ['n'] = 1,
    ['O'] = 1, ['o'] = 1,
    ['S'] = 1, ['s'] = 1,
    ['P'] = 1, ['p'] = 1,
    ['B'] = 1, ['b'] = 1,
    ['F'] = 1, ['I'] = 1
};

static inline SmilesAtomType char_to_atom(char c) {
    return ATOM_LOOKUP[(unsigned char)c];
}

static inline bool is_organic_atom(char c) {
    return IS_ORGANIC[(unsigned char)c];
}

static inline bool is_two_char_atom(char c1, char c2) {
    return (c1 == 'C' && c2 == 'l') || (c1 == 'B' && c2 == 'r');
}

/* Helper: Add edge to edge list */
static void add_edge(ParserState* state, int from, int to, SmilesBondType bond_type) {
    if (state->num_edges >= state->edge_capacity) {
        state->edge_capacity *= 2;
        state->edges = (Edge*)realloc(state->edges, state->edge_capacity * sizeof(Edge));
    }
    state->edges[state->num_edges].from = from;
    state->edges[state->num_edges].to = to;
    state->edges[state->num_edges].bond_type = bond_type;
    state->num_edges++;
}

static int add_atom(ParserState* state, SmilesAtomType type) {
    if (state->num_atoms >= state->atom_capacity) {
        state->atom_capacity *= 2;
        state->atoms = (SmilesAtom*)realloc(state->atoms, state->atom_capacity * sizeof(SmilesAtom));
        state->current_valence = (int*)realloc(state->current_valence, state->atom_capacity * sizeof(int));
    }
    state->atoms[state->num_atoms].type = type;
    state->atoms[state->num_atoms].charge = 0;
    state->atoms[state->num_atoms].hydrogen_count = 0;
    state->current_valence[state->num_atoms] = 0;
    return state->num_atoms++;
}

// Helper function to parse content within brackets like [NH4+]
static bool parse_bracket_atom_content(const char* content, size_t length, SmilesAtomType* out_type, int* out_charge, int* out_h_count) {
    *out_type = SMILES_ATOM_UNKNOWN;
    *out_charge = 0;
    *out_h_count = 0;

    const char* ptr = content;
    const char* end = content + length;

    // 1. Parse atomic symbol (e.g., N in NH4+)
    // Can be 1 or 2 characters. First char uppercase. Second char lowercase.
    if (ptr < end && isupper(*ptr)) {
        char atom_chars[3] = {0};
        atom_chars[0] = *ptr;
        ptr++;

        if (ptr < end && islower(*ptr)) {
            atom_chars[1] = *ptr;
            ptr++;
        }
        
        // Convert string to SmilesAtomType
        if (strcmp(atom_chars, "N") == 0) *out_type = SMILES_ATOM_N;
        else if (strcmp(atom_chars, "C") == 0) *out_type = SMILES_ATOM_C;
        else if (strcmp(atom_chars, "O") == 0) *out_type = SMILES_ATOM_O;
        else if (strcmp(atom_chars, "S") == 0) *out_type = SMILES_ATOM_S;
        else if (strcmp(atom_chars, "P") == 0) *out_type = SMILES_ATOM_P;
        // Add more atoms as needed
        else return false; // Unknown atom type
    } else {
        return false; // Expected atomic symbol
    }

    // 2. Parse hydrogen count (e.g., H4)
    if (ptr < end && *ptr == 'H') {
        ptr++;
        if (ptr < end && isdigit(*ptr)) {
            *out_h_count = atoi(ptr);
            while (ptr < end && isdigit(*ptr)) ptr++;
        } else {
            *out_h_count = 1; // Default to H1 if no digit
        }
    }

    // 3. Parse charge (e.g., + or +1 or ++ or -)
    if (ptr < end && (*ptr == '+' || *ptr == '-')) {
        char initial_charge_char = *ptr;
        int sign = (initial_charge_char == '+') ? 1 : -1;
        ptr++;
        int charge_val = 1; // Default to 1 if no digit

        if (ptr < end && isdigit(*ptr)) {
            charge_val = atoi(ptr);
            while (ptr < end && isdigit(*ptr)) ptr++;
        } else if (ptr < end && *ptr == initial_charge_char) { // e.g., "++"
            charge_val = 2; // Default to 2 if repeated + or -
            ptr++;
        }
        *out_charge = sign * charge_val;
    }

    return true;
}


/* Helper: Allocate graph with arena allocation (single malloc for all data) */
static SmilesGraph* smiles_graph_alloc_arena(int num_atoms, int num_edges) {
    /* Calculate total size needed:
     *   - SmilesGraph struct
     *   - atoms array
     *   - row_ptr array
     *   - col_indices array
     *   - bond_types array
     */
    size_t graph_size = sizeof(SmilesGraph);
    size_t atoms_size = num_atoms * sizeof(SmilesAtom);
    size_t row_ptr_size = (num_atoms + 1) * sizeof(int);
    size_t col_indices_size = num_edges * sizeof(int);
    size_t bond_types_size = num_edges * sizeof(SmilesBondType);

    size_t total_size = graph_size + atoms_size + row_ptr_size +
                        col_indices_size + bond_types_size;

    /* Allocate single contiguous block */
    char* arena = (char*)calloc(1, total_size);
    if (!arena) return NULL;

    /* Partition arena into sections */
    SmilesGraph* graph = (SmilesGraph*)arena;
    char* ptr = arena + graph_size;

    graph->atoms = (SmilesAtom*)ptr;
    ptr += atoms_size;

    graph->row_ptr = (int*)ptr;
    ptr += row_ptr_size;

    graph->col_indices = (int*)ptr;
    ptr += col_indices_size;

    graph->bond_types = (SmilesBondType*)ptr;

    graph->num_atoms = num_atoms;
    graph->num_edges = num_edges;

    return graph;
}

/* Helper: Convert edge list to CSR */
static void build_csr(SmilesGraph* graph, Edge* edges, int num_edges, int num_atoms) {
    /* CSR arrays already allocated by arena, just need to populate */
    graph->num_edges = num_edges;

    /* Count degree of each atom */
    for (int i = 0; i < num_edges; i++) {
        graph->row_ptr[edges[i].from + 1]++;
    }

    /* Cumulative sum for row_ptr */
    for (int i = 0; i < num_atoms; i++) {
        graph->row_ptr[i + 1] += graph->row_ptr[i];
    }

    /* Fill col_indices and bond_types */
    int* current = (int*)calloc(num_atoms, sizeof(int));
    for (int i = 0; i < num_edges; i++) {
        int from = edges[i].from;
        int pos = graph->row_ptr[from] + current[from];
        graph->col_indices[pos] = edges[i].to;
        graph->bond_types[pos] = edges[i].bond_type;
        current[from]++;
    }
    free(current);
}

SmilesGraph* smiles_parse(const char* smiles_string) {
    if (!smiles_string || *smiles_string == '\0') {
        return NULL;
    }

    /* Initialize parser state */
    ParserState state = {0};
    SmilesGraph* graph = NULL;
    bool error = false;

    state.atom_capacity = 16;
    state.atoms = (SmilesAtom*)calloc(state.atom_capacity, sizeof(SmilesAtom));
    state.current_valence = (int*)calloc(state.atom_capacity, sizeof(int));
    state.edge_capacity = 32;
    state.edges = (Edge*)malloc(state.edge_capacity * sizeof(Edge));
    state.branch_capacity = 16;
    state.branch_stack = (int*)malloc(state.branch_capacity * sizeof(int));
    state.branch_sp = 0;
    state.last_atom = -1;

    for (int i = 0; i < 100; i++) {
        state.rings[i].atom_idx = -1;
    }

    /* Tokenize and parse */
    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, smiles_string);

    SmilesBondType pending_bond = SMILES_BOND_SINGLE;

    while (1) {
        SmilesToken token = smiles_tokenizer_next(&tokenizer);

        if (token.type == SMILES_TOKEN_EOF || token.type == SMILES_TOKEN_ERROR) {
            if (token.type == SMILES_TOKEN_ERROR) error = true;
            break;
        }

        SmilesAtomType atom_type = SMILES_ATOM_UNKNOWN;
        int charge = 0;
        int h_count = 0;
        int atom_idx = -1;

        if (token.type == SMILES_TOKEN_ATOM_ORGANIC) {
            atom_type = char_to_atom(token.start[0]);
            atom_idx = add_atom(&state, atom_type);
        } else if (token.type == SMILES_TOKEN_ATOM_BRACKET) {
            const char* bracket_content = token.start + 1;
            size_t bracket_length = token.length - 2; // Remove [ and ]

            if (!parse_bracket_atom_content(bracket_content, bracket_length, &atom_type, &charge, &h_count)) {
                error = true;
                break;
            }
            atom_idx = add_atom(&state, atom_type);
            state.atoms[atom_idx].charge = charge;
            state.atoms[atom_idx].hydrogen_count = h_count;
        }


        if (atom_idx != -1) { // If an atom was successfully added
            /* Connect to previous atom */
            if (state.last_atom != -1) {
                add_edge(&state, state.last_atom, atom_idx, pending_bond);
                add_edge(&state, atom_idx, state.last_atom, pending_bond);

                /* Valence Check */
                state.current_valence[state.last_atom] += pending_bond;
                state.current_valence[atom_idx] += pending_bond;

                // Include explicit hydrogens in valence calculation
                int valence1 = state.current_valence[state.last_atom] + state.atoms[state.last_atom].hydrogen_count;
                int valence2 = state.current_valence[atom_idx] + state.atoms[atom_idx].hydrogen_count;

                if (valence1 > MAX_VALENCE[state.atoms[state.last_atom].type] ||
                    valence2 > MAX_VALENCE[state.atoms[atom_idx].type]) {
                    error = true;
                    break;
                }
            }

            state.last_atom = atom_idx;
            pending_bond = SMILES_BOND_SINGLE;  /* Reset */
        }
        else if (token.type == SMILES_TOKEN_BOND_SINGLE) {
            pending_bond = SMILES_BOND_SINGLE;
        }
        else if (token.type == SMILES_TOKEN_BOND_DOUBLE) {
            pending_bond = SMILES_BOND_DOUBLE;
        }
        else if (token.type == SMILES_TOKEN_BOND_TRIPLE) {
            pending_bond = SMILES_BOND_TRIPLE;
        }
        else if (token.type == SMILES_TOKEN_BOND_AROMATIC) {
            pending_bond = SMILES_BOND_AROMATIC;
        }
        else if (token.type == SMILES_TOKEN_BRANCH_OPEN) {
            /* Push current atom to stack */
            if (state.branch_sp >= state.branch_capacity) {
                state.branch_capacity *= 2;
                state.branch_stack = (int*)realloc(state.branch_stack, state.branch_capacity * sizeof(int));
            }
            state.branch_stack[state.branch_sp++] = state.last_atom;
        }
        else if (token.type == SMILES_TOKEN_BRANCH_CLOSE) {
            /* Pop from stack */
            if (state.branch_sp > 0) {
                state.last_atom = state.branch_stack[--state.branch_sp];
            }
        }
        else if (token.type == SMILES_TOKEN_RING_CLOSURE) {
            int ring_num = token.ring_number;
            if (state.rings[ring_num].atom_idx == -1) {
                /* Opening ring closure */
                state.rings[ring_num].atom_idx = state.last_atom;
                state.rings[ring_num].bond_type = pending_bond;
            } else {
                /* Closing ring closure */
                int other_atom_idx = state.rings[ring_num].atom_idx;
                SmilesBondType bond = state.rings[ring_num].bond_type;
                add_edge(&state, state.last_atom, other_atom_idx, bond);
                add_edge(&state, other_atom_idx, state.last_atom, bond);

                /* Valence Check */
                state.current_valence[state.last_atom] += bond;
                state.current_valence[other_atom_idx] += bond;
                
                // Include explicit hydrogens in valence calculation
                int valence1 = state.current_valence[state.last_atom] + state.atoms[state.last_atom].hydrogen_count;
                int valence2 = state.current_valence[other_atom_idx] + state.atoms[other_atom_idx].hydrogen_count;

                if (valence1 > MAX_VALENCE[state.atoms[state.last_atom].type] ||
                    valence2 > MAX_VALENCE[state.atoms[other_atom_idx].type]) {
                    error = true;
                    break;
                }
                
                state.rings[ring_num].atom_idx = -1;  /* Reset */
            }
            pending_bond = SMILES_BOND_SINGLE;  /* Reset */
        }
    }

    if (!error) {
        /* Build final graph with arena allocation (single malloc) */
        graph = smiles_graph_alloc_arena(state.num_atoms, state.num_edges);
        if (graph) {
            /* Copy atoms from temporary state to arena */
            memcpy(graph->atoms, state.atoms, state.num_atoms * sizeof(SmilesAtom));
            build_csr(graph, state.edges, state.num_edges, state.num_atoms);
        }
    }

    /* Cleanup temporary state */
    free(state.atoms);
    free(state.current_valence);
    free(state.edges);
    free(state.branch_stack);

    return graph;
}

void smiles_graph_free(SmilesGraph* graph) {
    if (!graph) return;

    /* Arena allocation: everything in one block, single free */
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

/* ===== CANONICALIZATION (Morgan Algorithm) ===== */

static const char* atom_type_to_symbol(SmilesAtomType type) {
    switch (type) {
        case SMILES_ATOM_C: return "C";
        case SMILES_ATOM_N: return "N";
        case SMILES_ATOM_O: return "O";
        case SMILES_ATOM_S: return "S";
        case SMILES_ATOM_P: return "P";
        default: return "C";
    }
}

/* Simplified Morgan algorithm for canonical ordering */
static void compute_morgan_numbers(const SmilesGraph* graph, int* morgan, int iterations) {
    /* Allocate two buffers for ping-pong (eliminates 10 malloc/free per call) */
    int* buffer_a = (int*)malloc(graph->num_atoms * sizeof(int));
    int* buffer_b = (int*)malloc(graph->num_atoms * sizeof(int));

    /* Initialize buffer_a with degree */
    for (int i = 0; i < graph->num_atoms; i++) {
        buffer_a[i] = graph->row_ptr[i + 1] - graph->row_ptr[i];
    }

    int* current = buffer_a;
    int* next = buffer_b;

    /* Iterate to propagate connectivity with pointer swapping */
    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 0; i < graph->num_atoms; i++) {
            int sum = current[i];
            for (int j = graph->row_ptr[i]; j < graph->row_ptr[i + 1]; j++) {
                int neighbor = graph->col_indices[j];
                sum += current[neighbor];
            }
            next[i] = sum;
        }

        /* Swap pointers instead of memcpy */
        int* temp = current;
        current = next;
        next = temp;
    }

    /* Copy final result to output (only 1 memcpy instead of 10) */
    memcpy(morgan, current, graph->num_atoms * sizeof(int));

    /* Free both buffers */
    free(buffer_a);
    free(buffer_b);
}

/* Simple canonical SMILES generation (MVP) */
char* smiles_canonicalize(const char* smiles_string) {
    if (!smiles_string) return NULL;

    /* Parse input */
    SmilesGraph* graph = smiles_parse(smiles_string);
    if (!graph || graph->num_atoms == 0) {
        smiles_graph_free(graph);
        return NULL;
    }

    /* Compute Morgan numbers */
    int* morgan = (int*)calloc(graph->num_atoms, sizeof(int));
    compute_morgan_numbers(graph, morgan, 3);

    /* Find starting atom (highest Morgan number, break ties by atom type) */
    int start_atom = 0;
    for (int i = 1; i < graph->num_atoms; i++) {
        if (morgan[i] > morgan[start_atom]) {
            start_atom = i;
        } else if (morgan[i] == morgan[start_atom]) {
            /* Tie-break by atomic number (priority: O > N > C) */
            if (graph->atoms[i].type < graph->atoms[start_atom].type) {
                start_atom = i;
            }
        }
    }

    /* Generate canonical SMILES via DFS from start_atom */
    char* canonical = (char*)malloc(1024);  /* Simplified: fixed buffer */
    canonical[0] = '\0';

    bool* visited = (bool*)calloc(graph->num_atoms, sizeof(bool));
    int* stack = (int*)malloc(graph->num_atoms * sizeof(int));
    int sp = 0;

    stack[sp++] = start_atom;

    while (sp > 0) {
        int current = stack[--sp];
        if (visited[current]) continue;
        visited[current] = true;

        /* Append atom symbol */
        strcat(canonical, atom_type_to_symbol(graph->atoms[current].type));

        /* Add neighbors to stack (sorted by Morgan number) */
        int neighbor_count = graph->row_ptr[current + 1] - graph->row_ptr[current];
        for (int i = 0; i < neighbor_count; i++) {
            int neighbor = graph->col_indices[graph->row_ptr[current] + i];
            if (!visited[neighbor]) {
                stack[sp++] = neighbor;
            }
        }
    }

    free(visited);
    free(stack);
    free(morgan);
    smiles_graph_free(graph);

    return canonical;
}

void smiles_free_string(char* str) {
    free(str);
}

/* ===== TOKENIZER IMPLEMENTATION (DDD + DFA) ===== */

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
