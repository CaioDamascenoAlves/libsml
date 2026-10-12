/* With the cycle cap lowered to 2, a size-8 URF with 4 relevant cycles makes
 * aromaticity approximate (and says so). */
#include <stdio.h>
#define SMILES_AROMATIC_CYCLE_CAP 2
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

int main(void) {
    SmilesGraph* g = smiles_parse_ex("C12CC(C2)CC3CC(C3)C1", SMILES_PARSE_FULL_VALIDATION);
    int ok = g && smiles_aromaticity_is_approximate(g);
    printf(ok ? "  [OK] approximate flag set\n" : "  [FAIL] approximate flag not set\n");
    SmilesGraph* h = smiles_parse_ex("c1ccccc1", SMILES_PARSE_FULL_VALIDATION);
    int ok2 = h && !smiles_aromaticity_is_approximate(h);
    printf(ok2 ? "  [OK] benzene exact\n" : "  [FAIL] benzene approximate\n");
    smiles_graph_free(g);
    smiles_graph_free(h);
    return (ok && ok2) ? 0 : 1;
}
