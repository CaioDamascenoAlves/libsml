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

int main(void) {
    printf("=== Aromaticity on relevant cycles ===\n");
    test_partial_kekule_naphthalene();
    test_existing_behaviour();
    printf(rt_failures ? "  %d failure(s)\n" : "  aromaticity tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
