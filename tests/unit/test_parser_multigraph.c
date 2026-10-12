/* Parser rejects SMILES that would build a multigraph or leave a ring open
 * (OpenSMILES): self-bond, duplicate bond, unclosed ring-closure digit. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

static int failures = 0;

static void expect_rejected(const char* smi, const char* why) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    if (g != NULL) {
        failures++;
        printf("  [FAIL] %s accepted (%s)\n", smi, why);
        smiles_graph_free(g);
    } else {
        printf("  [OK] %s rejected (%s)\n", smi, why);
    }
}

static void expect_accepted(const char* smi) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
    if (g == NULL) {
        failures++;
        printf("  [FAIL] %s rejected\n", smi);
    } else {
        printf("  [OK] %s accepted\n", smi);
        smiles_graph_free(g);
    }
}

int main(void) {
    printf("=== Multigraph / unclosed-ring rejection ===\n");
    expect_rejected("C11", "self-bond");
    expect_rejected("C12CC12", "duplicate single bond via two closures");
    expect_rejected("C1=C1", "duplicate bond: chain bond plus closure");
    expect_rejected("C1CC", "unclosed ring");
    expect_rejected("C1CCC2", "unclosed ring");
    expect_accepted("C1CC1");
    expect_accepted("C1CC2CCC1C2");
    expect_accepted("C1.C1");             /* ring bond across a dot is legal */
    expect_accepted("c1ccccc1.Cl");
    return failures == 0 ? 0 : 1;
}
