/**
 * TDD Tests for SWAR Parser
 * Methodology: Red-Green-Refactor
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <immintrin.h>
#include "../include/vme_swar_parser.h"

// ============================================================================
// TEST SUITE: Character Classification
// ============================================================================

void test_classify_uppercase() {
    printf("TEST: Classify uppercase letters...\n");

    const char input[] = "CNOPS";
    CharClass output[5] = {0};

    classify_chars_scalar(input, output, 5);

    assert(output[0] == CHAR_CLASS_UPPER); // C
    assert(output[1] == CHAR_CLASS_UPPER); // N
    assert(output[2] == CHAR_CLASS_UPPER); // O
    assert(output[3] == CHAR_CLASS_UPPER); // P
    assert(output[4] == CHAR_CLASS_UPPER); // S

    printf("  ✓ PASS\n");
}

void test_classify_lowercase() {
    printf("TEST: Classify lowercase (aromatic) letters...\n");

    const char input[] = "cnops";
    CharClass output[5] = {0};

    classify_chars_scalar(input, output, 5);

    assert(output[0] == CHAR_CLASS_LOWER); // c
    assert(output[1] == CHAR_CLASS_LOWER); // n
    assert(output[2] == CHAR_CLASS_LOWER); // o
    assert(output[3] == CHAR_CLASS_LOWER); // p
    assert(output[4] == CHAR_CLASS_LOWER); // s

    printf("  ✓ PASS\n");
}

void test_classify_digits() {
    printf("TEST: Classify digits (ring closures)...\n");

    const char input[] = "01239";
    CharClass output[5] = {0};

    classify_chars_scalar(input, output, 5);

    for (int i = 0; i < 5; i++) {
        assert(output[i] == CHAR_CLASS_DIGIT);
    }

    printf("  ✓ PASS\n");
}

void test_classify_bonds() {
    printf("TEST: Classify bond symbols...\n");

    const char input[] = "-=#:";
    CharClass output[4] = {0};

    classify_chars_scalar(input, output, 4);

    assert(output[0] == CHAR_CLASS_BOND); // -
    assert(output[1] == CHAR_CLASS_BOND); // =
    assert(output[2] == CHAR_CLASS_BOND); // #
    assert(output[3] == CHAR_CLASS_BOND); // :

    printf("  ✓ PASS\n");
}

void test_classify_branches() {
    printf("TEST: Classify branch symbols...\n");

    const char input[] = "()";
    CharClass output[2] = {0};

    classify_chars_scalar(input, output, 2);

    assert(output[0] == CHAR_CLASS_BRANCH); // (
    assert(output[1] == CHAR_CLASS_BRANCH); // )

    printf("  ✓ PASS\n");
}

void test_classify_brackets() {
    printf("TEST: Classify bracket symbols...\n");

    const char input[] = "[]";
    CharClass output[2] = {0};

    classify_chars_scalar(input, output, 2);

    assert(output[0] == CHAR_CLASS_BRACKET); // [
    assert(output[1] == CHAR_CLASS_BRACKET); // ]

    printf("  ✓ PASS\n");
}

void test_classify_stereochemistry() {
    printf("TEST: Classify stereochemistry (slashes)...\n");

    const char input[] = "/\\";
    CharClass output[2] = {0};

    classify_chars_scalar(input, output, 2);

    assert(output[0] == CHAR_CLASS_SLASH); // /
    assert(output[1] == CHAR_CLASS_SLASH); // backslash

    printf("  ✓ PASS\n");
}

void test_classify_terminators() {
    printf("TEST: Classify terminators...\n");

    const char input[] = "\n\0";
    CharClass output[2] = {0};

    classify_chars_scalar(input, output, 2);

    assert(output[0] == CHAR_CLASS_TERM); // \n
    assert(output[1] == CHAR_CLASS_TERM); // \0

    printf("  ✓ PASS\n");
}

void test_classify_smiles_string() {
    printf("TEST: Classify complete SMILES string (CC(C)C)...\n");

    const char input[] = "CC(C)C";
    CharClass output[6] = {0};

    classify_chars_scalar(input, output, 6);

    assert(output[0] == CHAR_CLASS_UPPER); // C
    assert(output[1] == CHAR_CLASS_UPPER); // C
    assert(output[2] == CHAR_CLASS_BRANCH); // (
    assert(output[3] == CHAR_CLASS_UPPER); // C
    assert(output[4] == CHAR_CLASS_BRANCH); // )
    assert(output[5] == CHAR_CLASS_UPPER); // C

    printf("  ✓ PASS\n");
}

void test_classify_benzene() {
    printf("TEST: Classify benzene (c1ccccc1)...\n");

    const char input[] = "c1ccccc1";
    CharClass output[8] = {0};

    classify_chars_scalar(input, output, 8);

    assert(output[0] == CHAR_CLASS_LOWER); // c
    assert(output[1] == CHAR_CLASS_DIGIT); // 1
    assert(output[2] == CHAR_CLASS_LOWER); // c
    assert(output[3] == CHAR_CLASS_LOWER); // c
    assert(output[4] == CHAR_CLASS_LOWER); // c
    assert(output[5] == CHAR_CLASS_LOWER); // c
    assert(output[6] == CHAR_CLASS_LOWER); // c
    assert(output[7] == CHAR_CLASS_DIGIT); // 1

    printf("  ✓ PASS\n");
}

void test_classify_bracket_atom() {
    printf("TEST: Classify bracket atom ([NH4+])...\n");

    const char input[] = "[NH4+]";
    CharClass output[6] = {0};

    classify_chars_scalar(input, output, 6);

    assert(output[0] == CHAR_CLASS_BRACKET); // [
    assert(output[1] == CHAR_CLASS_UPPER);   // N
    assert(output[2] == CHAR_CLASS_UPPER);   // H
    assert(output[3] == CHAR_CLASS_DIGIT);   // 4
    // + is not classified yet (will be CHAR_CLASS_IGNORE for now)
    assert(output[5] == CHAR_CLASS_BRACKET); // ]

    printf("  ✓ PASS\n");
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

int main() {
    printf("=== SWAR Parser Tests (TDD: RED Phase) ===\n\n");
    printf("Running Character Classification Tests...\n\n");

    test_classify_uppercase();
    test_classify_lowercase();
    test_classify_digits();
    test_classify_bonds();
    test_classify_branches();
    test_classify_brackets();
    test_classify_stereochemistry();
    test_classify_terminators();
    test_classify_smiles_string();
    test_classify_benzene();
    test_classify_bracket_atom();

    printf("\n=================================\n");
    printf("All tests passed! ✓\n");
    printf("=================================\n");

    return 0;
}
