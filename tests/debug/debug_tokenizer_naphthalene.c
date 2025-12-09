/**
 * @file debug_tokenizer_naphthalene.c
 * @brief Debug tokenizer for naphthalene SMILES
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define COLOR_CYAN    "\033[0;36m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_RESET   "\033[0m"

const char* token_type_name(SmilesTokenType type) {
    switch (type) {
        case SMILES_TOKEN_ATOM_ORGANIC: return "ATOM_ORGANIC";
        case SMILES_TOKEN_ATOM_BRACKET: return "ATOM_BRACKET";
        case SMILES_TOKEN_BOND_SINGLE: return "BOND_SINGLE";
        case SMILES_TOKEN_BOND_DOUBLE: return "BOND_DOUBLE";
        case SMILES_TOKEN_BOND_TRIPLE: return "BOND_TRIPLE";
        case SMILES_TOKEN_BOND_AROMATIC: return "BOND_AROMATIC";
        case SMILES_TOKEN_BRANCH_OPEN: return "BRANCH_OPEN";
        case SMILES_TOKEN_BRANCH_CLOSE: return "BRANCH_CLOSE";
        case SMILES_TOKEN_RING_CLOSURE: return "RING_CLOSURE";
        case SMILES_TOKEN_EOF: return "EOF";
        case SMILES_TOKEN_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void debug_tokenize(const char* smiles) {
    printf("\n%s=== Tokenizing: %s ===%s\n", COLOR_CYAN, smiles, COLOR_RESET);
    
    SmilesTokenizer tokenizer;
    smiles_tokenizer_init(&tokenizer, smiles);
    
    int token_num = 0;
    while (1) {
        SmilesToken token = smiles_tokenizer_next(&tokenizer);
        
        if (token.type == SMILES_TOKEN_EOF || token.type == SMILES_TOKEN_ERROR) {
            printf("%sToken %d: %s%s\n", COLOR_YELLOW, token_num, 
                   token_type_name(token.type), COLOR_RESET);
            break;
        }
        
        // Print token with content
        char content[32] = {0};
        strncpy(content, token.start, token.length < 31 ? token.length : 31);
        
        printf("Token %d: %-20s | content='%s'", 
               token_num, token_type_name(token.type), content);
        
        if (token.type == SMILES_TOKEN_RING_CLOSURE) {
            printf(" | ring_num=%d", token.ring_number);
        }
        
        printf("\n");
        token_num++;
    }
}

int main() {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════╗\n");
    printf("║  NAPHTHALENE TOKENIZER DEBUG                         ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n");
    
    // Test failing SMILES
    debug_tokenize("c1ccc2ccccc2c1");
    
    // Test working SMILES
    debug_tokenize("c1ccc2c(c1)cccc2");
    debug_tokenize("c1cccc2ccccc12");
    
    // Simple test
    debug_tokenize("c1ccccc1");
    
    printf("\n");
    return 0;
}
