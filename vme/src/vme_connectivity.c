#include "../include/vme_connectivity.h"
#include "../include/vme_swar_parser.h"
#include "../../include/smiles.h" // For enums
#include <string.h>
#include <stdlib.h>
#include <immintrin.h>

// Minimal Atom LUT (expand later)
static int32_t ATOM_LUT[256];
static int lut_initialized = 0;

static void init_lut() {
    if (lut_initialized) return;
    memset(ATOM_LUT, SMILES_ATOM_UNKNOWN, sizeof(ATOM_LUT));
    ATOM_LUT['C'] = SMILES_ATOM_C;
    ATOM_LUT['c'] = SMILES_ATOM_C; // Aromatic C is still C type usually, or separate? smiles.h uses SMILES_ATOM_C
    ATOM_LUT['N'] = SMILES_ATOM_N;
    ATOM_LUT['n'] = SMILES_ATOM_N;
    ATOM_LUT['O'] = SMILES_ATOM_O;
    ATOM_LUT['o'] = SMILES_ATOM_O;
    ATOM_LUT['S'] = SMILES_ATOM_S;
    ATOM_LUT['s'] = SMILES_ATOM_S;
    ATOM_LUT['F'] = SMILES_ATOM_F;
    ATOM_LUT['P'] = SMILES_ATOM_P;
    ATOM_LUT['I'] = SMILES_ATOM_I;
    ATOM_LUT['B'] = SMILES_ATOM_B;
    // Add others as needed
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
    LocalEdge edges[2048]; // Sufficient for most molecules
    int edge_count = 0;
    int branch_stack[128];
    int branch_sp = 0;
    int rings[100];
    for(int k=0; k<100; k++) rings[k] = -1;

    int last_atom = -1;
    uint8_t pending_bond = SMILES_BOND_SINGLE; // Default
    
    int32_t* atoms = out_atoms + base_atom_offset;
    int atom_count = 0;

    // Find length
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
        classes = (CharClass*)malloc((len + 32) * sizeof(CharClass));
    }
    
    classify_chars_avx2(input, classes, len);

    for (int i = 0; i < len; i++) {
        char c = input[i];
        CharClass cls = classes[i];

        if (cls == CHAR_CLASS_UPPER || cls == CHAR_CLASS_LOWER) {
            // Check capacity
            if (atom_count >= max_atoms) { 
                if (len > 2048) free(classes); 
                return NULL; 
            }

            // Atom
            int32_t type = ATOM_LUT[(unsigned char)c];
            if (type == SMILES_ATOM_UNKNOWN) type = SMILES_ATOM_C; // Fallback

            atoms[atom_count] = type;
            int current_atom = atom_count++;

            // Connect
            if (last_atom != -1) {
                if (edge_count >= 2048) { 
                    if (len > 2048) free(classes); 
                    return NULL; 
                } // Overflow
                edges[edge_count++] = (LocalEdge){last_atom, current_atom, pending_bond};
            }

            last_atom = current_atom;
            // Reset bond to single (or aromatic if both are aromatic? Simplify to single for now)
            pending_bond = SMILES_BOND_SINGLE; 
        }
        else if (cls == CHAR_CLASS_BRANCH) {
            if (c == '(') {
                if (branch_sp < 128) branch_stack[branch_sp++] = last_atom;
            } else if (c == ')') {
                if (branch_sp > 0) last_atom = branch_stack[--branch_sp];
            }
        }
        else if (cls == CHAR_CLASS_BOND) {
            if (c == '=') pending_bond = SMILES_BOND_DOUBLE;
            else if (c == '#') pending_bond = SMILES_BOND_TRIPLE;
            // else single
        }
        else if (cls == CHAR_CLASS_DIGIT) {
            int ring_idx = c - '0'; // 0-9
            if (rings[ring_idx] == -1) {
                // Open ring
                rings[ring_idx] = last_atom;
            } else {
                // Close ring
                int target = rings[ring_idx];
                if (last_atom != -1 && target != -1) {
                     if (edge_count >= 2048) { 
                        if (len > 2048) free(classes); 
                        return NULL; 
                     }
                     edges[edge_count++] = (LocalEdge){last_atom, target, pending_bond};
                }
                rings[ring_idx] = -1; // Reset
            }
        }
    }

    if (len > 2048) free(classes);
    
    // Build CSR
    
    uint32_t stack_row_ptr[1024];
    uint32_t* local_row_ptr = stack_row_ptr;
    if (atom_count + 1 > 1024) {
         local_row_ptr = (uint32_t*)calloc(atom_count + 1, sizeof(uint32_t));
    } else {
         memset(stack_row_ptr, 0, (atom_count + 1) * sizeof(uint32_t));
    }
    
    // Count degrees (undirected graph = 2 directed edges per bond)
    for (int i = 0; i < edge_count; i++) {
        local_row_ptr[edges[i].u + 1]++;
        local_row_ptr[edges[i].v + 1]++;
    }

    // Prefix sum
    for (int i = 0; i < atom_count; i++) {
        local_row_ptr[i+1] += local_row_ptr[i];
    }
    
    // Total edges (directed)
    int num_directed_edges = local_row_ptr[atom_count];
    if (base_edge_offset + num_directed_edges > max_edges) {
        if (atom_count + 1 > 1024) free(local_row_ptr);
        return NULL; // Overflow
    }

    // Fill col_idx (Scatter)
    // Need temporary current pointers
    uint32_t stack_current_pos[1024];
    uint32_t* current_pos = stack_current_pos;
    if (atom_count > 1024) {
        current_pos = (uint32_t*)malloc(atom_count * sizeof(uint32_t));
    }
    
    for(int i=0; i<atom_count; i++) current_pos[i] = local_row_ptr[i];

    for (int i = 0; i < edge_count; i++) {
        int u = edges[i].u;
        int v = edges[i].v;
        uint8_t type = edges[i].type;

        // u -> v
        int pos_u = current_pos[u]++;
        out_col_idx[base_edge_offset + pos_u] = base_atom_offset + v; // Global ID
        out_bond_types[base_edge_offset + pos_u] = type;

        // v -> u
        int pos_v = current_pos[v]++;
        out_col_idx[base_edge_offset + pos_v] = base_atom_offset + u; // Global ID
        out_bond_types[base_edge_offset + pos_v] = type;
    }

    // Copy row_ptr to output (Global Offsets)
    for (int i = 0; i <= atom_count; i++) {
        out_row_ptr[base_atom_offset + i] = local_row_ptr[i] + base_edge_offset;
    }

    // Fill Meta
    meta->atom_count = atom_count;
    meta->atom_offset = base_atom_offset;
    meta->bond_offset = base_edge_offset;

    if (atom_count + 1 > 1024) free(local_row_ptr);
    if (atom_count > 1024) free(current_pos);

    // Return next
    if (*end == '\0') return NULL;
    if (*end == '\r' && *(end+1) == '\n') return end + 2;
    return end + 1;
}