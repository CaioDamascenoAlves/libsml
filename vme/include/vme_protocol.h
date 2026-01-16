#ifndef VME_PROTOCOL_H
#define VME_PROTOCOL_H

#include <stdint.h>

/**
 * @brief Memory layout for molecule metadata (std430 alignment)
 * Matches struct MoleculeMeta in GLSL.
 * Size: 16 bytes.
 */
typedef struct {
    uint32_t atom_offset;  // Start index in atom_types buffer
    uint32_t bond_offset;  // Start index in bonds buffer (future use)
    uint32_t atom_count;   // Number of atoms to process
    float    result;       // Output: Calculated property (LogP)
} VmeMoleculeMeta;

/* 
 * GPU Buffer Bindings:
 * Set 0, Binding 0: int[] atom_types;       (Input)
 * Set 0, Binding 1: VmeMoleculeMeta[] meta; (Input/Output)
 * Set 0, Binding 2: float[] weights;        (Constant/Uniform)
 */

#endif /* VME_PROTOCOL_H */
