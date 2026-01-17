#include <immintrin.h>
#include <string.h>
#include <ctype.h>
#include <alloca.h>
#include "../../vme/include/vme_connectivity.h"
#include "../../include/smiles.h"

// Stack for branch processing
#define MAX_STACK_DEPTH 64
// Max ring closures (0-99)
#define MAX_RINGS 100

typedef struct {
    int atom_idx;
    // We might need to store bond type if ring closure bond is specified at opening
    // But simplified SMILES usually puts it at closure or both.
} RingClosure;

static inline int is_atom(char c) {
    // Simplified check: alphabetic characters (except H inside brackets?)
    // Note: This must match the logic in vme_swar_parse_fused
    return isalpha(c) && c != 'H'; // Very basic approximation, refine as needed
}

static inline int get_bond_type(char c) {
    switch (c) {
        case '-': return 1; // Single
        case '=': return 2; // Double
        case '#': return 3; // Triple
        case ':': return 4; // Aromatic
        // slash/backslash are directional single bonds, usually treated as single for graph connectivity
        case '/': return 1;
        case '\\': return 1; // Backslash (double escape required)
        default: return 1; // Implicit single
    }
}

// SIMD helper to find next structural character
// Structural chars: ( ) 0-9 % - = # : / (backslash)
// We can use a lookup table or range check.
// For AVX2, we can't easily check arbitrary sets without multiple cmps.
// But we can check for "not atom".

int vme_swar_extract_bonds(
    const char* input,
    size_t length,
    int atom_count,
    int base_bond_offset,
    uint32_t* out_row_ptr,
    uint32_t* out_col_idx,
    int max_edges
) {
    int stack[MAX_STACK_DEPTH];
    int stack_top = -1;
    
    // Ring state: -1 means unused, >=0 means atom index
    int rings[MAX_RINGS];
    for(int i=0; i<MAX_RINGS; i++) rings[i] = -1;

    int current_atom = -1; // Index relative to this molecule (0 to atom_count-1)
    int previous_atom = -1;
    
    // Reset row pointers (local range)
    // Note: out_row_ptr is global, but we write for the range [0, atom_count]
    // The caller is responsible for adjusting for base_atom_offset if needed?
    // The prototype says `out_row_ptr` size is `atom_count + 1`.
    // So this function produces a local CSR.
    memset(out_row_ptr, 0, (atom_count + 1) * sizeof(uint32_t));

    // We need a temporary edge list because CSR requires sorting or knowing degrees first.
    // Or we can do two passes.
    // Pass 1: Count degrees.
    // Pass 2: Fill edges.
    // For high performance, 2 passes over string might be better than reallocating.
    // Let's assume we can do it in one pass if we use a dynamic structure or upper bound?
    // No, CSR requires `row_ptr` to be cumulative. 
    
    // Let's implement a 2-pass approach for correct CSR generation.
    // Pass 1: Logic to determine connectivity and count degrees.
    // Pass 2: Fill adjacency.
    
    // Actually, to avoid code duplication, maybe we can write to a temporary Edge List and then convert?
    // An edge list is easier to append to.
    typedef struct {
        uint32_t u;
        uint32_t v;
    } Edge;
    // Stack alloc if small enough? 
    // atom_count <= 1024 usually. Max edges ~ 4 * atoms.
    // 4096 edges * 8 bytes = 32KB. Safe for stack? Maybe. 
    // Let's use heap or scratch memory if possible. 
    // For now, let's use a fixed size buffer on stack for speed if small, else malloc.
    
    Edge local_edges[4096]; // Capacity for ~1000 atoms
    int local_edge_count = 0;

    const char* ptr = input;
    const char* end = input + length;

    // TODO: Add bond_types[] output for GNN features
    // int bond_type = 1; // Default single
    
    // Parser loop
    // Note: This logic must perfectly sync with the atom counter in the parser!
    // The parser consumes: [A-Za-z] and [Bracket] as one atom.
    
    int atom_idx = 0;
    
    while (ptr < end && *ptr != ' ' && *ptr != '\t' && *ptr != '\n' && *ptr != '\0') {
        char c = *ptr;
        
        if (c == '[') {
            // Bracket atom
            previous_atom = (stack_top >= 0) ? stack[stack_top] : current_atom;
            current_atom = atom_idx++;
            
            // Connect to previous
            if (previous_atom != -1) {
                if (local_edge_count < 4096) {
                    local_edges[local_edge_count++] = (Edge){(uint32_t)previous_atom, (uint32_t)current_atom};
                    local_edges[local_edge_count++] = (Edge){(uint32_t)current_atom, (uint32_t)previous_atom};
                }
            }
            
            // Skip to ]
            while (ptr < end && *ptr != ']') ptr++;
            if (ptr < end) ptr++; // Skip ]
            continue;
        }
        
        if (isalpha(c) && c != 'H') { // Organic subset, H is usually virtual unless [H]
             // Organic atom
             // Logic for two-char atoms (Cl, Br)
             // Simplified: assume 1 char unless Cl/Br
             bool two_char = false;
             if (c == 'C' && ptr+1 < end && *(ptr+1) == 'l') two_char = true;
             if (c == 'B' && ptr+1 < end && *(ptr+1) == 'r') two_char = true;
             
             previous_atom = (stack_top >= 0) ? stack[stack_top] : current_atom;
             current_atom = atom_idx++;
             
             if (previous_atom != -1) {
                if (local_edge_count < 4096) {
                    local_edges[local_edge_count++] = (Edge){(uint32_t)previous_atom, (uint32_t)current_atom};
                    local_edges[local_edge_count++] = (Edge){(uint32_t)current_atom, (uint32_t)previous_atom};
                }
             }

             ptr += two_char ? 2 : 1;
             continue;
        }
        
        if (c == '(') {
            if (stack_top < MAX_STACK_DEPTH - 1) {
                stack[++stack_top] = current_atom;
            }
            ptr++;
            continue;
        }
        
        if (c == ')') {
            if (stack_top >= 0) {
                 // But wait, the loop variable 'current_atom' was meant to be the 'active' one.
                 // Let's change variable names to be clear.
                 // We need to restore 'current_atom' (the active one) when popping.
                 current_atom = stack[stack_top--];
            }
            ptr++;
            continue;
        }
        
        if (isdigit(c) || c == '%') {
            // Ring closure
            int ring_id = 0;
            if (c == '%') {
                if (ptr+2 < end && isdigit(*(ptr+1)) && isdigit(*(ptr+2))) {
                    ring_id = (*(ptr+1)-'0')*10 + (*(ptr+2)-'0');
                    ptr += 3;
                } else {
                    ptr++; // Error or single digit? 
                }
            } else {
                ring_id = c - '0';
                ptr++;
            }
            
            if (rings[ring_id] == -1) {
                rings[ring_id] = current_atom;
            } else {
                int target = rings[ring_id];
                if (local_edge_count < 4096) {
                    local_edges[local_edge_count++] = (Edge){(uint32_t)current_atom, (uint32_t)target};
                    local_edges[local_edge_count++] = (Edge){(uint32_t)target, (uint32_t)current_atom};
                }
                rings[ring_id] = -1;
            }
            continue;
        }
        
        // Bonds (currently ignored, will be used for bond_types[] output)
        // int type = get_bond_type(c);
        // if (type > 1) bond_type = type; // Store for next connection
        ptr++;
    }

    // CSR Construction
    // 1. Calculate degrees
    for (int i = 0; i < local_edge_count; i++) {
        out_row_ptr[local_edges[i].u + 1]++;
    }
    
    // 2. Prefix sum (Row Pointers)
    for (int i = 0; i < atom_count; i++) {
        out_row_ptr[i+1] += out_row_ptr[i];
    }
    
    // 3. Shift Row Pointers by base_bond_offset (Global Addressing)
    for (int i = 0; i <= atom_count; i++) {
        out_row_ptr[i] += base_bond_offset;
    }
    
    // 4. Fill Column Indices
    // We need a running offset for each row
    uint32_t* current_offset = (uint32_t*)alloca(atom_count * sizeof(uint32_t));
    memset(current_offset, 0, atom_count * sizeof(uint32_t));
    
    // Check global buffer limit
    if (base_bond_offset + local_edge_count > max_edges) {
        return -1; // Overflow
    }
    
    for (int i = 0; i < local_edge_count; i++) {
        uint32_t u = local_edges[i].u;
        uint32_t v = local_edges[i].v;
        
        int pos = base_bond_offset + out_row_ptr[u] + current_offset[u];
        out_col_idx[pos] = v;
        current_offset[u]++;
    }
    
    return local_edge_count;
}
