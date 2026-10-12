/* Aromaticity evaluated on relevant cycles (URFs) instead of the old DFS rings. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static void test_partial_kekule_naphthalene(void) {
    /* Second ring written in Kekule form; the old fundamental basis merged it
     * into a 10-ring (> 8, never aromatic), so atoms 4..7 were not marked. */
    SmilesGraph* g = smiles_parse_ex("c1ccc2C=CC=Cc2c1", SMILES_PARSE_FULL_VALIDATION);
    RT_CHECK(g != NULL, "parses");
    for (int i = 4; i <= 7; i++)
        RT_CHECK(g && g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE, "atom %d aromatic", i);
    RT_CHECK(!smiles_aromaticity_is_approximate(g), "exact");
    smiles_graph_free(g);
}

static void test_existing_behaviour(void) {
    const char* aromatic[] = { "c1ccccc1", "c1ccncc1", "c1cc[nH]c1", "c1ccoc1", "c1ccc2[nH]ccc2c1" };
    for (int k = 0; k < 5; k++) {
        SmilesGraph* g = smiles_parse_ex(aromatic[k], SMILES_PARSE_FULL_VALIDATION);
        RT_CHECK(g != NULL, "%s parses", aromatic[k]);
        for (int i = 0; g && i < g->num_atoms; i++)
            RT_CHECK(g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE, "%s atom %d aromatic", aromatic[k], i);
        smiles_graph_free(g);
    }
    SmilesGraph* g = smiles_parse_ex("C1CCCCC1", SMILES_PARSE_FULL_VALIDATION);
    for (int i = 0; i < 6; i++) RT_CHECK(g->atoms[i].is_aromatic != SMILES_AROMATIC_TRUE, "cyclohexane not aromatic");
    smiles_graph_free(g);
}

/* Hückel candidates must be sp2-capable: a saturated or exocyclic-carbonyl
 * atom fused to an aromatic ring must not turn that ring aromatic. Expected
 * sets are RDKit 2025.09.3 GetIsAromatic verdicts (checked by hand). */
static void test_sp2_precondition(void) {
    static const struct { const char* smi; int n; int arom[16]; } cases[] = {
        { "c1ccc2CCCCc2c1", 6, { 0, 1, 2, 3, 8, 9 } },                 /* tetralin */
        { "c1ccc2OCCc2c1", 6, { 0, 1, 2, 3, 7, 8 } },                  /* 2,3-dihydrobenzofuran */
        { "O=C1NC(=O)c2ccccc12", 6, { 5, 6, 7, 8, 9, 10 } },           /* phthalimide */
        { "c1ccc2CCCc2c1", 6, { 0, 1, 2, 3, 7, 8 } },                  /* indane */
        { "c1ccc2C=CC=Cc2c1", 10, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 } },  /* partial Kekule naphthalene */
        /* ChEMBL molecules that moved away from RDKit in chem_regression */
        { "CCCN1CCO[C@H]2c3cc(C(N)=O)ccc3CC[C@@H]21", 6, { 8, 9, 10, 14, 15, 16 } },
        { "Cc1cccc(N2CCN(CCCON3C(=O)c4ccccc4C3=O)CC2)c1", 12,
          { 1, 2, 3, 4, 5, 17, 18, 19, 20, 21, 22, 27 } },
        { "CCOc1cc2cc3[n+](cc2cc1OC)CCc1cc2c(cc1-3)OCO2", 16,
          { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17, 18, 19, 20, 21, 22 } },
        { "CC1(C)CCC(C)(C)c2cc3c(ccn3C(=O)c3ccc(C(=O)O)cc3)cc21", 15,
          { 8, 9, 10, 11, 12, 13, 14, 17, 18, 19, 20, 24, 25, 26, 27 } },
        /* thiophene sultam: only the thiophene is aromatic */
        { "O=S1(=O)N=C(NCC)c2sccc21", 5, { 8, 9, 10, 11, 12 } },
        /* the parser types some aromatic-aliphatic bonds (ring closures, bonds
         * after a branch) as aromatic: only a DOUBLE bond proves sp2 */
        { "CCc1nc(O)c2c(n1)Nc1ccccc1C2", 12, { 2, 3, 4, 6, 7, 8, 10, 11, 12, 13, 14, 15 } },
        { "CC1=NN(CCOc2ccc3c(c2)Nc2ccccc2O3)C(=O)C1", 12,
          { 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 19 } },
        { "CSc1ccc2c(c1)N(CCC1CCCCN1C)c1ccccc1S2", 12,
          { 2, 3, 4, 5, 6, 7, 18, 19, 20, 21, 22, 23 } }
    };
    for (size_t k = 0; k < sizeof cases / sizeof cases[0]; k++) {
        SmilesGraph* g = smiles_parse_ex(cases[k].smi, SMILES_PARSE_FULL_VALIDATION);
        RT_CHECK(g != NULL, "%s parses", cases[k].smi);
        for (int i = 0; g && i < g->num_atoms; i++) {
            bool want = false;
            for (int j = 0; j < cases[k].n; j++) if (cases[k].arom[j] == i) want = true;
            bool got = g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE;
            RT_CHECK(got == want, "%s atom %d aromatic=%d expected %d", cases[k].smi, i, got, want);
        }
        smiles_graph_free(g);
    }
}

int main(void) {
    printf("=== Aromaticity on relevant cycles ===\n");
    test_partial_kekule_naphthalene();
    test_existing_behaviour();
    test_sp2_precondition();
    printf(rt_failures ? "  %d failure(s)\n" : "  aromaticity tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
