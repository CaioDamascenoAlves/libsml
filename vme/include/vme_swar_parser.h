#ifndef VME_SWAR_PARSER_H
#define VME_SWAR_PARSER_H

#include <stdint.h>

/**
 * Character classification for SMILES parsing
 */
typedef uint8_t CharClass;
enum {
    CHAR_CLASS_UPPER    = 0,  // A-Z
    CHAR_CLASS_LOWER    = 1,  // a-z
    CHAR_CLASS_DIGIT    = 2,  // 0-9
    CHAR_CLASS_BOND     = 3,  // -=#:
    CHAR_CLASS_BRANCH   = 4,  // ()
    CHAR_CLASS_SLASH    = 5,  // forward slash and backslash
    CHAR_CLASS_BRACKET  = 6,  // []
    CHAR_CLASS_PERCENT  = 7,  // %
    CHAR_CLASS_DOT      = 8,  // .
    CHAR_CLASS_TERM     = 9,  // newline and null
    CHAR_CLASS_IGNORE   = 10, // whitespace
};

/**
 * @brief Classify characters in input string (scalar version)
 * @param input Input string
 * @param output Output character classes
 * @param length Length of input
 */
void classify_chars_scalar(const char* input, CharClass* output, int length);

/**
 * @brief Classify characters using AVX2 SIMD (32 bytes at a time)
 * @param input Input string (should be 32-byte aligned for best performance)
 * @param output Output character classes
 * @param length Length of input (will process in chunks of 32)
 * @note Falls back to scalar for tail (<32 bytes)
 */
void classify_chars_avx2(const char* input, CharClass* output, int length);

/**
 * @brief Generate atom and structure bitmasks for a chunk of classified chars
 *
 * Uses AVX2 to produce two 32-bit masks from up to 32 input characters:
 * - atom_mask: bits set where UPPER, LOWER, or BRACKET chars appear
 * - struct_mask: bits set where DIGIT, BOND, BRANCH, or PERCENT chars appear
 *
 * @param input Raw input characters
 * @param len Number of valid characters (<=32)
 * @param out_atom_mask Output bitmask for atom positions
 * @param out_struct_mask Output bitmask for structure positions
 */
void generate_chunk_masks(const char* input, int len,
                          uint32_t* out_atom_mask, uint32_t* out_struct_mask);

/**
 * @brief Fused bitmask generation - single AVX2 pass without intermediate classification
 * @param input Raw input characters
 * @param len Number of valid characters (<=32)
 * @param out_atom_mask Output bitmask for atom positions (upper/lower/bracket)
 * @param out_struct_mask Output bitmask for structure positions (digit/bond/branch/percent)
 */
void generate_chunk_masks_fused(const char* input, int len,
                                uint32_t* out_atom_mask, uint32_t* out_struct_mask);

#endif // VME_SWAR_PARSER_H
