#include "../include/vme_connectivity.h"
#include "../include/vme_swar_parser.h"
#include "../../include/smiles.h"
#include <string.h>
#include <stdlib.h>
#include <immintrin.h>
#include <ctype.h>
#include <stdio.h>

extern const uint8_t CHAR_CLASS_LUT[256];

// Pre-computed Atom LUT
static int32_t ATOM_LUT[256];
static int lut_initialized = 0;

static void init_lut() {
    if (lut_initialized) return;
    for(int i=0; i<256; i++) ATOM_LUT[i] = SMILES_ATOM_UNKNOWN;
    ATOM_LUT['C'] = SMILES_ATOM_C; ATOM_LUT['c'] = SMILES_ATOM_C;
    ATOM_LUT['N'] = SMILES_ATOM_N; ATOM_LUT['n'] = SMILES_ATOM_N;
    ATOM_LUT['O'] = SMILES_ATOM_O; ATOM_LUT['o'] = SMILES_ATOM_O;
    ATOM_LUT['S'] = SMILES_ATOM_S; ATOM_LUT['s'] = SMILES_ATOM_S;
    ATOM_LUT['F'] = SMILES_ATOM_F; ATOM_LUT['f'] = SMILES_ATOM_F;
    ATOM_LUT['P'] = SMILES_ATOM_P; ATOM_LUT['p'] = SMILES_ATOM_P;
    ATOM_LUT['I'] = SMILES_ATOM_I; ATOM_LUT['i'] = SMILES_ATOM_I;
    ATOM_LUT['B'] = SMILES_ATOM_B; ATOM_LUT['b'] = SMILES_ATOM_B;
    lut_initialized = 1;
}

typedef struct {
    int u, v;
    uint8_t type;
} LocalEdge;

typedef struct {
    const char* input;
    int len;
    int max_atoms;
    int max_edges;
    int edge_capacity;
    int32_t* atoms;
    LocalEdge* edges;
    int atom_count;
    int edge_count;
    int branch_stack[256];
    int branch_sp;
    int rings[100];
    int last_atom;
    uint8_t pending_bond;
    int error;
} ParseState;

static inline void handle_atom(ParseState* s, int* i) {
    if (s->atom_count >= s->max_atoms) { s->error = 1; return; }
    char c = s->input[*i];
    int32_t type = SMILES_ATOM_C;

    if (c == '[') {
        int j = *i + 1;
        while (j < s->len && s->input[j] != ']') {
            if (isalpha(s->input[j])) {
                type = ATOM_LUT[(unsigned char)s->input[j]];
                if (type == SMILES_ATOM_UNKNOWN) type = SMILES_ATOM_C;
                break;
            }
            j++;
        }
        while (*i < s->len && s->input[*i] != ']') (*i)++;
    } else {
        type = ATOM_LUT[(unsigned char)c];
        if (type == SMILES_ATOM_UNKNOWN) type = SMILES_ATOM_C;
        if (*i + 1 < s->len) {
            char next_c = s->input[*i + 1];
            if (c == 'C' && next_c == 'l') { type = SMILES_ATOM_Cl; (*i)++; }
            else if (c == 'B' && next_c == 'r') { type = SMILES_ATOM_Br; (*i)++; }
        }
    }

    s->atoms[s->atom_count] = type;
    int current_atom = s->atom_count++;
    if (s->last_atom != -1) {
        if (s->edge_count >= s->edge_capacity) { s->error = 1; return; }
        s->edges[s->edge_count++] = (LocalEdge){s->last_atom, current_atom, s->pending_bond};
    }
    s->last_atom = current_atom;
    s->pending_bond = SMILES_BOND_SINGLE;
}

static inline void handle_branch(ParseState* s, int* i) {
    char c = s->input[*i];
    if (c == '(') {
        if (s->branch_sp < 256) s->branch_stack[s->branch_sp++] = s->last_atom;
    } else if (c == ')') {
        if (s->branch_sp > 0) s->last_atom = s->branch_stack[--s->branch_sp];
    }
}

static inline void handle_bond(ParseState* s, int* i) {
    char c = s->input[*i];
    if (c == '=') s->pending_bond = SMILES_BOND_DOUBLE;
    else if (c == '#') s->pending_bond = SMILES_BOND_TRIPLE;
}

static inline void handle_digit(ParseState* s, int* i) {
    int ring_idx = s->input[*i] - '0';
    if (s->rings[ring_idx] == -1) {
        s->rings[ring_idx] = s->last_atom;
    } else {
        int target = s->rings[ring_idx];
        if (s->last_atom != -1 && target != -1) {
            if (s->edge_count >= s->edge_capacity) { s->error = 1; return; }
            s->edges[s->edge_count++] = (LocalEdge){s->last_atom, target, s->pending_bond};
        }
        s->rings[ring_idx] = -1;
    }
}

static inline void handle_percent(ParseState* s, int* i) {
    if (*i + 2 < s->len && isdigit(s->input[*i+1]) && isdigit(s->input[*i+2])) {
        int r = (s->input[*i+1] - '0') * 10 + (s->input[*i+2] - '0');
        *i += 2;
        if (r < 100) {
            if (s->rings[r] == -1) s->rings[r] = s->last_atom;
            else {
                int target = s->rings[r];
                if (s->last_atom != -1 && target != -1) {
                    if (s->edge_count >= s->edge_capacity) { s->error = 1; return; }
                    s->edges[s->edge_count++] = (LocalEdge){s->last_atom, target, s->pending_bond};
                }
                s->rings[r] = -1;
            }
        }
    }
}

const char* vme_swar_extract_bonds(
    const char* restrict input,
    int32_t* restrict out_atoms,
    uint32_t* restrict out_row_ptr,
    uint32_t* restrict out_col_idx,
    uint8_t* restrict out_bond_types,
    VmeMoleculeMeta* restrict meta,
    int base_atom_offset,
    int base_edge_offset,
    int max_atoms,
    int max_edges
) {
    if (!lut_initialized) init_lut();

    const char* end = input;
    while (*end != '\0' && *end != '\n' && *end != '\r') end++;
    int len = end - input;
    if (len == 0) return (*end == '\0') ? NULL : end + 1;

    ParseState s = {0};
    s.input = input;
    s.len = len;
    s.max_atoms = max_atoms;
    s.max_edges = max_edges;
    s.atoms = out_atoms + base_atom_offset;
    s.last_atom = -1;
    s.pending_bond = SMILES_BOND_SINGLE;
    for(int k=0; k<100; k++) s.rings[k] = -1;

    LocalEdge stack_edges[2048];
    s.edges = stack_edges;
    s.edge_capacity = 2048;
    if (len > 1024) {
        s.edge_capacity = len * 4;
        s.edges = (LocalEdge*)malloc(s.edge_capacity * sizeof(LocalEdge));
    }

    // === HYBRID PIPELINE: inline for short, bit-scan for long ===
    int num_chunks = 0;
    uint32_t* atom_masks = NULL;
    uint32_t* struct_masks = NULL;
    int used_bitscan = 0;

    if (len <= 32) {
        // Fast path: direct LUT-based single-pass (no SIMD overhead for short strings)
        for (int i = 0; i < len; i++) {
            CharClass cls = CHAR_CLASS_LUT[(unsigned char)s.input[i]];
            switch(cls) {
                case CHAR_CLASS_UPPER:
                case CHAR_CLASS_LOWER:
                case CHAR_CLASS_BRACKET:
                    handle_atom(&s, &i); break;
                case CHAR_CLASS_BRANCH:
                    handle_branch(&s, &i); break;
                case CHAR_CLASS_BOND:
                    handle_bond(&s, &i); break;
                case CHAR_CLASS_DIGIT:
                    handle_digit(&s, &i); break;
                case CHAR_CLASS_PERCENT:
                    handle_percent(&s, &i); break;
                default: break;
            }
            if (s.error) goto error;
        }
    } else {
        // Long molecules: two-pass bit-scan pipeline
        used_bitscan = 1;
        num_chunks = (len + 31) / 32;
        uint32_t stack_atom_masks[64];
        uint32_t stack_struct_masks[64];
        atom_masks = stack_atom_masks;
        struct_masks = stack_struct_masks;
        if (num_chunks > 64) {
            atom_masks = (uint32_t*)malloc(num_chunks * sizeof(uint32_t));
            struct_masks = (uint32_t*)malloc(num_chunks * sizeof(uint32_t));
        }

        for (int c = 0; c < num_chunks; c++) {
            int chunk_len = (c < num_chunks - 1) ? 32 : (len - c * 32);
            generate_chunk_masks_fused(s.input + c * 32, chunk_len,
                                       &atom_masks[c], &struct_masks[c]);
        }

        for (int c = 0; c < num_chunks; c++) {
            int base = c * 32;
            uint32_t amask = atom_masks[c];
            uint32_t smask = struct_masks[c];
            uint32_t combined = amask | smask;
            while (combined) {
                int bit = __builtin_ctz(combined);
                int i = base + bit;
                if (i >= len) break;

                if (amask & (1U << bit)) {
                    handle_atom(&s, &i);
                    if (i > base + bit) {
                        int skip_to = i - base;
                        if (skip_to < 32) {
                            uint32_t clear = (skip_to < 31) ? ((1U << (skip_to + 1)) - 1) : 0xFFFFFFFF;
                            amask &= ~clear;
                            smask &= ~clear;
                            combined &= ~clear;
                        } else {
                            break;
                        }
                    }
                } else {
                    CharClass cls = CHAR_CLASS_LUT[(unsigned char)s.input[i]];
                    switch(cls) {
                        case CHAR_CLASS_BRANCH:  handle_branch(&s, &i); break;
                        case CHAR_CLASS_BOND:    handle_bond(&s, &i); break;
                        case CHAR_CLASS_DIGIT:   handle_digit(&s, &i); break;
                        case CHAR_CLASS_PERCENT: handle_percent(&s, &i); break;
                        default: break;
                    }
                }
                if (s.error) goto error;
                combined &= combined - 1;
            }
        }

        if (num_chunks > 64) {
            free(atom_masks);
            free(struct_masks);
        }
    }

    // CSR Construction
    uint32_t stack_row_ptr[2048];
    uint32_t* local_row_ptr = stack_row_ptr;
    if (s.atom_count + 1 > 2048) {
        local_row_ptr = (uint32_t*)calloc(s.atom_count + 1, sizeof(uint32_t));
    } else {
        memset(stack_row_ptr, 0, (s.atom_count + 1) * sizeof(uint32_t));
    }

    for (int i = 0; i < s.edge_count; i++) {
        local_row_ptr[s.edges[i].u + 1]++;
        local_row_ptr[s.edges[i].v + 1]++;
    }

    for (int i = 0; i < s.atom_count; i++) {
        local_row_ptr[i+1] += local_row_ptr[i];
    }

    int num_directed_edges = local_row_ptr[s.atom_count];
    if (base_edge_offset + num_directed_edges > max_edges) {
        if (s.atom_count + 1 > 2048) free(local_row_ptr);
        goto error;
    }

    uint32_t stack_current_pos[2048];
    uint32_t* current_pos = stack_current_pos;
    if (s.atom_count > 2048) {
        current_pos = (uint32_t*)malloc(s.atom_count * sizeof(uint32_t));
    }
    for(int i=0; i<s.atom_count; i++) current_pos[i] = local_row_ptr[i];

    for (int i = 0; i < s.edge_count; i++) {
        int u = s.edges[i].u;
        int v = s.edges[i].v;
        uint8_t type = s.edges[i].type;
        int pos_u = current_pos[u]++;
        out_col_idx[base_edge_offset + pos_u] = base_atom_offset + v;
        out_bond_types[base_edge_offset + pos_u] = type;
        int pos_v = current_pos[v]++;
        out_col_idx[base_edge_offset + pos_v] = base_atom_offset + u;
        out_bond_types[base_edge_offset + pos_v] = type;
    }

    for (int i = 0; i <= s.atom_count; i++) {
        out_row_ptr[base_atom_offset + i] = local_row_ptr[i] + base_edge_offset;
    }

    meta->atom_count = s.atom_count;
    meta->atom_offset = base_atom_offset;
    meta->bond_offset = base_edge_offset;

    if (s.atom_count + 1 > 2048) free(local_row_ptr);
    if (s.atom_count > 2048) free(current_pos);
    if (s.edges != stack_edges) free(s.edges);

    return (*end == '\0') ? NULL : (*end == '\r' && *(end+1) == '\n') ? end + 2 : end + 1;

error:
    if (used_bitscan && num_chunks > 64) {
        free(atom_masks);
        free(struct_masks);
    }
    if (s.edges != stack_edges) free(s.edges);
    return NULL;
}