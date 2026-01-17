#ifndef VME_SWAR_PARSER_H
#define VME_SWAR_PARSER_H

#include <stdint.h>

/**
 * Character classification for SMILES parsing
 */
typedef enum {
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
} CharClass;

/**
 * @brief Classify characters in input string (scalar version)
 * @param input Input string
 * @param output Output character classes
 * @param length Length of input
 */
void classify_chars_scalar(const char* input, CharClass* output, int length);

#endif // VME_SWAR_PARSER_H
