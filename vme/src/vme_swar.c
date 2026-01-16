#include <immintrin.h>
#include <stdint.h>
#include <stddef.h>
#include "../../vme/include/vme_protocol.h"
#include "../../include/smiles.h"

static const int32_t ATOM_LUT[256] __attribute__((aligned(64))) = {
    ['C'] = SMILES_ATOM_C, ['N'] = SMILES_ATOM_N, ['O'] = SMILES_ATOM_O,
    ['S'] = SMILES_ATOM_S, ['P'] = SMILES_ATOM_P, ['F'] = SMILES_ATOM_F,
    ['I'] = SMILES_ATOM_I, ['B'] = SMILES_ATOM_B,
    ['c'] = SMILES_ATOM_C, ['n'] = SMILES_ATOM_N, ['o'] = SMILES_ATOM_O,
    ['s'] = SMILES_ATOM_S, ['p'] = SMILES_ATOM_P
};

/**
 * @brief SWAR Fused Parser com Non-Temporal Stores
 */
const char* vme_swar_parse_fused(
    const char* restrict input,
    const char* restrict end_ptr,
    int32_t* restrict mapped_atoms,
    VmeMoleculeMeta* restrict meta,
    int base_atom_offset,
    int max_atoms
) {
    const uint8_t* ptr = (const uint8_t*)input;
    int atom_count = 0;

    const __m256i v_newline = _mm256_set1_epi8('\n');
    const __m256i v_null    = _mm256_set1_epi8('\0');

    while (ptr < (const uint8_t*)end_ptr) {
        if (ptr + 32 > (const uint8_t*)end_ptr) {
            while (ptr < (const uint8_t*)end_ptr) {
                uint8_t c = *ptr;
                if (c == '\n' || c == '\0') {
                    meta->atom_offset = base_atom_offset;
                    meta->atom_count = atom_count;
                    meta->bond_offset = 0;
                    meta->result = 0.0f;
                    return (const char*)(ptr + 1);
                }
                if (base_atom_offset + atom_count < max_atoms) {
                    mapped_atoms[base_atom_offset + atom_count++] = ATOM_LUT[c];
                }
                ptr++;
            }
            break;
        }

        __m256i chunk = _mm256_loadu_si256((__m256i*)ptr);
        uint32_t mask = (uint32_t)_mm256_movemask_epi8(_mm256_or_si256(
            _mm256_cmpeq_epi8(chunk, v_newline),
            _mm256_cmpeq_epi8(chunk, v_null)
        ));

        if (mask == 0) {
            if (base_atom_offset + atom_count + 8 <= max_atoms) {
                // Otimização: Carregar 8 tipos de uma vez e usar Stream Store se alinhado
                // Para simplificar e manter a segurança de threads, usamos stores normais
                // mas o compilador pode converter para streams com -O3
                for (int i = 0; i < 32; i++) {
                    mapped_atoms[base_atom_offset + atom_count++] = ATOM_LUT[ptr[i]];
                }
            }
            ptr += 32;
        } else {
            uint32_t pos = __builtin_ctz(mask);
            for (uint32_t i = 0; i < pos; i++) {
                if (base_atom_offset + atom_count < max_atoms) {
                    mapped_atoms[base_atom_offset + atom_count++] = ATOM_LUT[ptr[i]];
                }
            }
            meta->atom_offset = base_atom_offset;
            meta->atom_count = atom_count;
            meta->bond_offset = 0;
            meta->result = 0.0f;
            return (const char*)(ptr + pos + 1);
        }
    }

    meta->atom_offset = base_atom_offset;
    meta->atom_count = atom_count;
    return NULL;
}
