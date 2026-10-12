/* Internal building blocks of ring perception (smiles__ring_*). */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static int cmp_key(int a, int b, const void* ctx) {
    const int* key = (const int*)ctx;
    return (key[a] > key[b]) - (key[a] < key[b]);
}

static void test_sort_stable(void) {
    int key[8] = {3, 1, 2, 1, 3, 0, 2, 1};
    int idx[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    int tmp[8];
    int expect[8] = {5, 1, 3, 7, 2, 6, 0, 4};
    smiles__ring_sort(idx, tmp, 8, cmp_key, key);
    RT_CHECK(memcmp(idx, expect, sizeof expect) == 0, "stable index sort");
}

static SmilesGraph* parse0(const char* smi) {
    return smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
}

static void test_wl_benzene_single_class(void) {
    SmilesGraph* g = parse0("c1ccccc1");
    int rank[6];
    RT_CHECK(smiles__ring_wl_ranks(g, rank), "wl ok");
    for (int i = 0; i < 6; i++) RT_CHECK(rank[i] == 0, "benzene atom %d rank %d", i, rank[i]);
    smiles_graph_free(g);
}

static void test_wl_toluene_classes(void) {
    SmilesGraph* g = parse0("Cc1ccccc1");   /* 0 methyl, 1 ipso, 2/6 ortho, 3/5 meta, 4 para */
    int r[7];
    RT_CHECK(smiles__ring_wl_ranks(g, r), "wl ok");
    RT_CHECK(r[2] == r[6] && r[3] == r[5], "symmetric pairs share ranks");
    RT_CHECK(r[0] != r[1] && r[1] != r[2] && r[2] != r[3] && r[3] != r[4] && r[0] != r[4],
             "five distinct classes");
    smiles_graph_free(g);
}

static void test_wl_permutation_invariant(void) {
    SmilesGraph* g = parse0("CC(=O)Nc1ccc(O)cc1");
    int n = g->num_atoms, perm[16], r1[16], r2[16];
    unsigned seed = 7;
    for (int i = 0; i < n; i++) perm[i] = i;
    rt_shuffle(perm, n, &seed);
    SmilesGraph* h = rt_permute(g, perm);
    RT_CHECK(smiles__ring_wl_ranks(g, r1) && smiles__ring_wl_ranks(h, r2), "wl ok");
    for (int i = 0; i < n; i++) RT_CHECK(r1[i] == r2[perm[i]], "rank of atom %d invariant", i);
    smiles_graph_free(g);
    smiles_graph_free(h);
}

int main(void) {
    printf("=== Ring perception: internals ===\n");
    test_sort_stable();
    test_wl_benzene_single_class();
    test_wl_toluene_classes();
    test_wl_permutation_invariant();
    printf(rt_failures ? "  %d failure(s)\n" : "  all internal ring tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
