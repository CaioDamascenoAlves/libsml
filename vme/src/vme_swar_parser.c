/**
 * SWAR Full Parser Implementation
 * TDD: Green Phase - Minimal implementation to pass tests
 * REFACTOR Phase: AVX2 optimization
 */

#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <immintrin.h>
#include "../include/vme_swar_parser.h"

// Lookup table: 256 entries, one per ASCII character
static const uint8_t CHAR_CLASS_LUT[256] __attribute__((aligned(64))) = {
    ['\0'] = CHAR_CLASS_TERM,
    ['\n'] = CHAR_CLASS_TERM,
    ['\r'] = CHAR_CLASS_IGNORE,
    [' '] = CHAR_CLASS_IGNORE,
    ['\t'] = CHAR_CLASS_IGNORE,
    ['#'] = CHAR_CLASS_BOND,
    ['%'] = CHAR_CLASS_PERCENT,
    ['('] = CHAR_CLASS_BRANCH,
    [')'] = CHAR_CLASS_BRANCH,
    ['-'] = CHAR_CLASS_BOND,
    ['.'] = CHAR_CLASS_DOT,
    ['/'] = CHAR_CLASS_SLASH,
    ['0' ... '9'] = CHAR_CLASS_DIGIT,
    [':'] = CHAR_CLASS_BOND,
    ['='] = CHAR_CLASS_BOND,
    ['A' ... 'Z'] = CHAR_CLASS_UPPER,
    ['['] = CHAR_CLASS_BRACKET,
    ['\\'] = CHAR_CLASS_SLASH,
    [']'] = CHAR_CLASS_BRACKET,
    ['a' ... 'z'] = CHAR_CLASS_LOWER,
};

/**
 * @brief Classify characters (scalar version)
 * This is the GREEN phase: minimal implementation to pass tests
 */
void classify_chars_scalar(const char* input, CharClass* output, int length) {
    for (int i = 0; i < length; i++) {
        unsigned char c = (unsigned char)input[i];
        output[i] = CHAR_CLASS_LUT[c];
    }
}

/**
 * @brief Classify characters using AVX2 SIMD with parallel shuffle lookup
 * REFACTOR phase: TRUE SIMD implementation using shuffle
 *
 * Strategy: Use two 16-byte LUTs for low/high nibbles, combine with OR
 */
void classify_chars_avx2(const char* input, CharClass* output, int length) {
    // Build LUTs for nibble-based lookup (16 entries each, for 0x0-0xF)
    // Low nibble LUT: classify based on low 4 bits
    static const uint8_t lut_low[16] __attribute__((aligned(16))) = {
        CHAR_CLASS_IGNORE, // 0x_0
        CHAR_CLASS_IGNORE, // 0x_1
        CHAR_CLASS_IGNORE, // 0x_2
        CHAR_CLASS_BOND,   // 0x_3 (#=)
        CHAR_CLASS_IGNORE, // 0x_4
        CHAR_CLASS_PERCENT, // 0x_5 (%)
        CHAR_CLASS_IGNORE, // 0x_6
        CHAR_CLASS_IGNORE, // 0x_7
        CHAR_CLASS_BRANCH, // 0x_8 (()
        CHAR_CLASS_BRANCH, // 0x_9 ())
        CHAR_CLASS_TERM,   // 0x_A (\n)
        CHAR_CLASS_IGNORE, // 0x_B
        CHAR_CLASS_SLASH,  // 0x_C (backslash 0x5C)
        CHAR_CLASS_BOND,   // 0x_D (-)
        CHAR_CLASS_DOT,    // 0x_E (.)
        CHAR_CLASS_SLASH,  // 0x_F (/ forward slash)
    };

    // High nibble LUT: classify based on high 4 bits
    static const uint8_t lut_high[16] __attribute__((aligned(16))) = {
        CHAR_CLASS_TERM,   // 0x0_ (\0)
        CHAR_CLASS_IGNORE, // 0x1_
        CHAR_CLASS_IGNORE, // 0x2_
        CHAR_CLASS_DIGIT,  // 0x3_ (0-9, :)
        CHAR_CLASS_UPPER,  // 0x4_ (A-Z)
        CHAR_CLASS_BRACKET, // 0x5_ ([, ], backslash)
        CHAR_CLASS_LOWER,  // 0x6_ (a-z)
        CHAR_CLASS_LOWER,  // 0x7_ (a-z continued)
        CHAR_CLASS_IGNORE, // 0x8_
        CHAR_CLASS_IGNORE, // 0x9_
        CHAR_CLASS_IGNORE, // 0xA_
        CHAR_CLASS_IGNORE, // 0xB_
        CHAR_CLASS_IGNORE, // 0xC_
        CHAR_CLASS_IGNORE, // 0xD_
        CHAR_CLASS_IGNORE, // 0xE_
        CHAR_CLASS_IGNORE, // 0xF_
    };

    __m256i lut_low_vec = _mm256_broadcastsi128_si256(_mm_load_si128((const __m128i*)lut_low));
    __m256i lut_high_vec = _mm256_broadcastsi128_si256(_mm_load_si128((const __m128i*)lut_high));
    __m256i mask_low = _mm256_set1_epi8(0x0F);

    int i = 0;

    // Process 32 bytes at a time
    for (; i + 32 <= length; i += 32) {
        __m256i chunk = _mm256_loadu_si256((const __m256i*)(input + i));

        // Extract low and high nibbles
        __m256i nibble_low = _mm256_and_si256(chunk, mask_low);
        __m256i nibble_high = _mm256_srli_epi16(_mm256_andnot_si256(mask_low, chunk), 4);

        // Shuffle-based lookup
        __m256i class_low = _mm256_shuffle_epi8(lut_low_vec, nibble_low);
        __m256i class_high = _mm256_shuffle_epi8(lut_high_vec, nibble_high);

        // Combine: prioritize high nibble (more discriminative)
        // For most characters, high nibble determines class
        __m256i result = _mm256_or_si256(class_low, class_high);

        // Store results
        _mm256_storeu_si256((__m256i*)(output + i), result);
    }

    // Tail: process remaining bytes with scalar
    for (; i < length; i++) {
        unsigned char c = (unsigned char)input[i];
        output[i] = CHAR_CLASS_LUT[c];
    }
}
