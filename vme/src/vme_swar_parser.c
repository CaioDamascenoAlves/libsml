/**
 * SWAR Full Parser Implementation
 * REFACTOR Phase: Robust AVX2 optimization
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

void classify_chars_scalar(const char* input, CharClass* output, int length) {
    for (int i = 0; i < length; i++) {
        unsigned char c = (unsigned char)input[i];
        output[i] = CHAR_CLASS_LUT[c];
    }
}

/**
 * @brief Classify characters using AVX2 SIMD with Range Checks + LUT
 */
void classify_chars_avx2(const char* input, CharClass* output, int length) {
    int i = 0;

    // Constants for range checks
    __m256i lower_a = _mm256_set1_epi8('a' - 1);
    __m256i lower_z = _mm256_set1_epi8('z' + 1);
    __m256i upper_A = _mm256_set1_epi8('A' - 1);
    __m256i upper_Z = _mm256_set1_epi8('Z' + 1);
    __m256i digit_0 = _mm256_set1_epi8('0' - 1);
    __m256i digit_9 = _mm256_set1_epi8('9' + 1);

    // Classes
    __m256i cls_lower = _mm256_set1_epi8(CHAR_CLASS_LOWER);
    __m256i cls_upper = _mm256_set1_epi8(CHAR_CLASS_UPPER);
    __m256i cls_digit = _mm256_set1_epi8(CHAR_CLASS_DIGIT);

    // Process 32 bytes at a time
    for (; i + 32 <= length; i += 32) {
        __m256i chunk = _mm256_loadu_si256((const __m256i*)(input + i));

        // Range checks
        // a <= c <= z
        __m256i is_lower = _mm256_and_si256(_mm256_cmpgt_epi8(chunk, lower_a), _mm256_cmpgt_epi8(lower_z, chunk));
        // A <= c <= Z
        __m256i is_upper = _mm256_and_si256(_mm256_cmpgt_epi8(chunk, upper_A), _mm256_cmpgt_epi8(upper_Z, chunk));
        // 0 <= c <= 9
        __m256i is_digit = _mm256_and_si256(_mm256_cmpgt_epi8(chunk, digit_0), _mm256_cmpgt_epi8(digit_9, chunk));

        // Initial result based on ranges
        __m256i result = _mm256_setzero_si256();
        result = _mm256_blendv_epi8(result, cls_lower, is_lower);
        result = _mm256_blendv_epi8(result, cls_upper, is_upper);
        result = _mm256_blendv_epi8(result, cls_digit, is_digit);
        
        __m256i is_alpha_digit = _mm256_or_si256(is_lower, _mm256_or_si256(is_upper, is_digit));
        
        int mask = _mm256_movemask_epi8(is_alpha_digit);
        
        // Store result (partially correct)
        _mm256_storeu_si256((__m256i*)(output + i), result);
        
        // If not all bits set (meaning some non-alpha chars found), fix them up scalar
        if (mask != -1) { // 0xFFFFFFFF means all bytes are alpha/digit
            uint32_t not_alpha_mask = ~mask;
            const char* chunk_ptr = input + i;
            CharClass* out_ptr = output + i;
            
            while (not_alpha_mask) {
                int idx = __builtin_ctz(not_alpha_mask);
                out_ptr[idx] = CHAR_CLASS_LUT[(unsigned char)chunk_ptr[idx]];
                not_alpha_mask &= not_alpha_mask - 1;
            }
        }
    }

    // Tail
    for (; i < length; i++) {
        unsigned char c = (unsigned char)input[i];
        output[i] = CHAR_CLASS_LUT[c];
    }
}
