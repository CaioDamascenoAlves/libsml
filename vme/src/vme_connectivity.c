#include "../include/vme_connectivity.h"
#include "../include/vme_swar_parser.h"
#include "../../include/smiles.h" // For enums
#include <string.h>
#include <stdlib.h>
#include <immintrin.h>
#include <ctype.h>
#include <stdio.h> // For debug prints if needed

// Minimal Atom LUT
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
    int u;
    int v;
    uint8_t type;
} LocalEdge;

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

    // Local state
    // Use dynamic allocation for large molecules, stack for small
    LocalEdge stack_edges[2048];
    LocalEdge* edges = stack_edges;
    int edge_capacity = 2048;
    int edge_count = 0;
    
    int branch_stack[256];
    int branch_sp = 0;
    
    int rings[100];
    for(int k=0; k<100; k++) rings[k] = -1;

    int last_atom = -1;
    uint8_t pending_bond = SMILES_BOND_SINGLE; 
    
    int32_t* atoms = out_atoms + base_atom_offset;
    int atom_count = 0;

    const char* end = input;
    while (*end != '\0' && *end != '\n' && *end != '\r') end++;
    int len = end - input;

    if (len == 0) {
        if (*end == '\0') return NULL;
        return end + 1;
    }

    CharClass stack_classes[2048];
    CharClass* classes = stack_classes;
    if (len > 2048) {
        // Use calloc to zero-initialize and prevent use of uninitialized values
        classes = (CharClass*)calloc(len + 32, sizeof(CharClass));
        if (len > 1024) {
            edge_capacity = len * 4;
            edges = (LocalEdge*)malloc(edge_capacity * sizeof(LocalEdge));
        }
    } else {
        // Zero only what we use (avg ~50 bytes) instead of full 2048 bytes
        memset(stack_classes, 0, len * sizeof(CharClass));
    }

    classify_chars_avx2(input, classes, len);

    for (int i = 0; i < len; i++) {
        char c = input[i];
        CharClass cls = classes[i];

        if (cls == CHAR_CLASS_UPPER || cls == CHAR_CLASS_LOWER || cls == CHAR_CLASS_BRACKET) {
            if (atom_count >= max_atoms) { goto error; }

            int32_t type = SMILES_ATOM_C; 
            
            if (c == '[') {
                int j = i + 1;
                while (j < len && input[j] != ']') {
                    if (isalpha(input[j])) {
                        type = ATOM_LUT[(unsigned char)input[j]];
                        if (type == SMILES_ATOM_UNKNOWN) type = SMILES_ATOM_C;
                        break; 
                    }
                    j++;
                }
                while (i < len && input[i] != ']') i++;
            } else {
                type = ATOM_LUT[(unsigned char)c];
                if (type == SMILES_ATOM_UNKNOWN) type = SMILES_ATOM_C;

                if (i + 1 < len) {
                    char next_c = input[i+1];
                    if (c == 'C' && next_c == 'l') { type = SMILES_ATOM_Cl; i++; }
                    else if (c == 'B' && next_c == 'r') { type = SMILES_ATOM_Br; i++; }
                }
            }

            atoms[atom_count] = type;
            int current_atom = atom_count++;

            if (last_atom != -1) {
                if (edge_count >= edge_capacity) { goto error; }
                edges[edge_count++] = (LocalEdge){last_atom, current_atom, pending_bond};
            }

            last_atom = current_atom;
            pending_bond = SMILES_BOND_SINGLE; 
        }
        else if (cls == CHAR_CLASS_BRANCH) {
            if (c == '(') {
                if (branch_sp < 256) branch_stack[branch_sp++] = last_atom;
            } else if (c == ')') {
                if (branch_sp > 0) last_atom = branch_stack[--branch_sp];
            }
        }
        else if (cls == CHAR_CLASS_BOND) {
            if (c == '=') pending_bond = SMILES_BOND_DOUBLE;
            else if (c == '#') pending_bond = SMILES_BOND_TRIPLE;
        }
        else if (cls == CHAR_CLASS_DIGIT) {
            int ring_idx = c - '0'; // 0-9
            if (rings[ring_idx] == -1) {
                rings[ring_idx] = last_atom;
            } else {
                int target = rings[ring_idx];
                if (last_atom != -1 && target != -1) {
                     if (edge_count >= edge_capacity) { goto error; }
                     edges[edge_count++] = (LocalEdge){last_atom, target, pending_bond};
                }
                rings[ring_idx] = -1;
            }
        }
        else if (c == '%') {
             if (i + 2 < len && isdigit(input[i+1]) && isdigit(input[i+2])) {
                 int r = (input[i+1] - '0') * 10 + (input[i+2] - '0');
                 i += 2; 
                 if (r < 100) {
                     if (rings[r] == -1) rings[r] = last_atom;
                     else {
                         int target = rings[r];
                         if (last_atom != -1 && target != -1) {
                             if (edge_count >= edge_capacity) { goto error; }
                             edges[edge_count++] = (LocalEdge){last_atom, target, pending_bond};
                         }
                         rings[r] = -1;
                     }
                 }
             }
        }
    }

    uint32_t stack_row_ptr[2048];
    uint32_t* local_row_ptr = stack_row_ptr;
    if (atom_count + 1 > 2048) {
         local_row_ptr = (uint32_t*)calloc(atom_count + 1, sizeof(uint32_t));
    } else {
         // Zero only used portion (avg ~40 atoms) instead of full 2048
         memset(stack_row_ptr, 0, (atom_count + 1) * sizeof(uint32_t));
    }

    for (int i = 0; i < edge_count; i++) {
        local_row_ptr[edges[i].u + 1]++;
        local_row_ptr[edges[i].v + 1]++;
    }

    for (int i = 0; i < atom_count; i++) {
        local_row_ptr[i+1] += local_row_ptr[i];
    }
    
    int num_directed_edges = local_row_ptr[atom_count];
    if (base_edge_offset + num_directed_edges > max_edges) {
        if (atom_count + 1 > 2048) free(local_row_ptr);
        goto error;
    }

    uint32_t stack_current_pos[2048];
    uint32_t* current_pos = stack_current_pos;
    if (atom_count > 2048) {
        current_pos = (uint32_t*)malloc(atom_count * sizeof(uint32_t));
    }
    
    for(int i=0; i<atom_count; i++) current_pos[i] = local_row_ptr[i];

    for (int i = 0; i < edge_count; i++) {
        int u = edges[i].u;
        int v = edges[i].v;
        uint8_t type = edges[i].type;

        int pos_u = current_pos[u]++;
        out_col_idx[base_edge_offset + pos_u] = base_atom_offset + v; 
        out_bond_types[base_edge_offset + pos_u] = type;

        int pos_v = current_pos[v]++;
        out_col_idx[base_edge_offset + pos_v] = base_atom_offset + u; 
        out_bond_types[base_edge_offset + pos_v] = type;
    }

    for (int i = 0; i <= atom_count; i++) {
        out_row_ptr[base_atom_offset + i] = local_row_ptr[i] + base_edge_offset;
    }

    meta->atom_count = atom_count;
    meta->atom_offset = base_atom_offset;
    meta->bond_offset = base_edge_offset;

    if (atom_count + 1 > 2048) free(local_row_ptr);
    if (atom_count > 2048) free(current_pos);
    if (len > 2048) free(classes);
    if (edges != stack_edges) free(edges);

    if (*end == '\0') return NULL;
    if (*end == '\r' && *(end+1) == '\n') return end + 2;
    return end + 1;

error:
    // Free all potentially allocated buffers to prevent memory leaks
    if (len > 2048) free(classes);
    if (edges != stack_edges) free(edges);
    // Note: local_row_ptr and current_pos might not be allocated yet depending on where error occurred
    // They are stack-allocated by default, so safe to ignore here
    return NULL;
}