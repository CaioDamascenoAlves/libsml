#define SMILES_IMPLEMENTATION
#include "../include/smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../include/smiles_properties.h"
#include <stdio.h>
#include <assert.h>

static void test(const char* smiles, const int* expected_h, int n) {
    SmilesGraph* g = smiles_parse(smiles);
    assert(g && "parse failed");
    smiles_detect_rings(g);
    smiles_detect_aromaticity(g);
    assert(g->num_atoms == n);
    printf("  %s: ", smiles);
    int ok = 1;
    for (int i = 0; i < n; i++) {
        int h = smiles_atom_total_hydrogens(g, i);
        printf("atom[%d]=%d(exp=%d) ", i, h, expected_h[i]);
        if (h != expected_h[i]) ok = 0;
    }
    printf("%s\n", ok ? "OK" : "FAIL");
    fflush(stdout);
    assert(ok);
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Implicit Hydrogen Tests ===\n");

    /* CCO (ethanol): C(3H) C(2H) O(1H) */
    { int e[] = {3, 2, 1}; test("CCO", e, 3); }

    /* C (methane): C(4H) */
    { int e[] = {4}; test("C", e, 1); }

    /* C=C (ethene): C(2H) C(2H) */
    { int e[] = {2, 2}; test("C=C", e, 2); }

    /* C#N (hydrogen cyanide): C(1H) N(0H) */
    { int e[] = {1, 0}; test("C#N", e, 2); }

    /* c1ccccc1 (benzene): each aromatic C has 1H */
    { int e[] = {1, 1, 1, 1, 1, 1}; test("c1ccccc1", e, 6); }

    /* O (water): O(2H) */
    { int e[] = {2}; test("O", e, 1); }

    /* N (ammonia): N(3H) */
    { int e[] = {3}; test("N", e, 1); }

    /* [NH4+] (ammonium): bracket atom, explicit H=4 */
    { int e[] = {4}; test("[NH4+]", e, 1); }

    /* CC(=O)O (acetic acid): C(3) C(0) O(0) O(1) */
    { int e[] = {3, 0, 0, 1}; test("CC(=O)O", e, 4); }

    /* c1ccncc1 (pyridine): 5 aromatic C with 1H each, N with 0H */
    { int e[] = {1, 1, 1, 0, 1, 1}; test("c1ccncc1", e, 6); }

    /* c1cc[nH]c1 (pyrrole): 4 aromatic C with 1H, N with 1H */
    { int e[] = {1, 1, 1, 1, 1}; test("c1cc[nH]c1", e, 5); }

    /* c1ccoc1 (furan): 4 aromatic C with 1H, O with 0H */
    { int e[] = {1, 1, 1, 0, 1}; test("c1ccoc1", e, 5); }

    /* c1ccsc1 (thiophene): 4 aromatic C with 1H, S with 0H */
    { int e[] = {1, 1, 1, 0, 1}; test("c1ccsc1", e, 5); }

    /* ClC(Cl)Cl (chloroform): Cl(0) C(1) Cl(0) Cl(0) */
    { int e[] = {0, 1, 0, 0}; test("ClC(Cl)Cl", e, 4); }

    /* [N+](=O)([O-])c1ccccc1 (nitrobenzene):
     * [N+]:0H, =O:0H, [O-]:0H, c(bonded to N):0H, rest c:1H each */
    { int e[] = {0, 0, 0, 0, 1, 1, 1, 1, 1}; test("[N+](=O)([O-])c1ccccc1", e, 9); }

    /* CC(C)(C)C (neopentane): central C has 0H */
    { int e[] = {3, 0, 3, 3, 3}; test("CC(C)(C)C", e, 5); }

    /* Fused ring: benzothiazole c1ccc2ncsc2c1 */
    /* c:1H c:1H c:1H c:0H(fused,deg3) n:0H c:1H(C2,deg2) s:0H c:0H(fused,deg3) c:1H */
    { int e[] = {1, 1, 1, 0, 0, 1, 0, 0, 1}; test("c1ccc2ncsc2c1", e, 9); }

    /* Indole c1ccc2[nH]ccc2c1 - N has explicit H from bracket */
    { int e[] = {1, 1, 1, 0, 1, 1, 1, 0, 1}; test("c1ccc2[nH]ccc2c1", e, 9); }

    /* Naphthalene c1ccc2ccccc2c1 */
    { int e[] = {1, 1, 1, 0, 1, 1, 1, 1, 0, 1}; test("c1ccc2ccccc2c1", e, 10); }

    printf("\nAll implicit hydrogen tests passed!\n");
    return 0;
}
