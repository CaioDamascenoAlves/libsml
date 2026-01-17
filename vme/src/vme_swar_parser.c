/**
 * SWAR Full Parser Implementation
 * TDD: Green Phase - Minimal implementation to pass tests
 */

#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include "../include/vme_swar_parser.h"

/**
 * @brief Classify characters (scalar version)
 * This is the GREEN phase: minimal implementation to pass tests
 */
void classify_chars_scalar(const char* input, CharClass* output, int length) {
    for (int i = 0; i < length; i++) {
        unsigned char c = input[i];

        if (c >= 'A' && c <= 'Z') {
            output[i] = CHAR_CLASS_UPPER;
        } else if (c >= 'a' && c <= 'z') {
            output[i] = CHAR_CLASS_LOWER;
        } else if (c >= '0' && c <= '9') {
            output[i] = CHAR_CLASS_DIGIT;
        } else if (c == '-' || c == '=' || c == '#' || c == ':') {
            output[i] = CHAR_CLASS_BOND;
        } else if (c == '(' || c == ')') {
            output[i] = CHAR_CLASS_BRANCH;
        } else if (c == '/' || c == '\\') {
            output[i] = CHAR_CLASS_SLASH;
        } else if (c == '[' || c == ']') {
            output[i] = CHAR_CLASS_BRACKET;
        } else if (c == '%') {
            output[i] = CHAR_CLASS_PERCENT;
        } else if (c == '.') {
            output[i] = CHAR_CLASS_DOT;
        } else if (c == '\n' || c == '\0') {
            output[i] = CHAR_CLASS_TERM;
        } else {
            output[i] = CHAR_CLASS_IGNORE;
        }
    }
}
