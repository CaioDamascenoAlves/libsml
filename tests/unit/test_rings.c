/* Public ring-perception API: SSSR, Unique Ring Families, smallest rings. */
#include <stdio.h>
#include <math.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static void test_api_null_and_acyclic(void) {
    const int* p = NULL;
    RT_CHECK(smiles_urf_count(NULL) == 0, "urf_count(NULL)");
    RT_CHECK(smiles_urf_size(NULL, 0) == -1, "urf_size(NULL)");
    RT_CHECK(smiles_urf_atoms(NULL, 0, &p) == -1 && p == NULL, "urf_atoms(NULL)");
    RT_CHECK(smiles_atom_smallest_ring(NULL, 0) == -1, "atom_smallest_ring(NULL)");
    RT_CHECK(!smiles_aromaticity_is_approximate(NULL), "approximate(NULL)");
    SmilesGraph* g = smiles_parse_ex("CCO", SMILES_PARSE_DETECT_RINGS);
    RT_CHECK(g && g->ring_info == NULL, "acyclic: ring_info NULL");
    RT_CHECK(smiles_urf_count(g) == 0, "acyclic: 0 URFs");
    RT_CHECK(smiles_atom_smallest_ring(g, 1) == 0, "acyclic: atom not in ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 3) == -1, "acyclic: invalid atom");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 1) == 0, "acyclic: bridge bond");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 2) == -1, "acyclic: not bonded");
    RT_CHECK(smiles_atom_urfs(g, 0, &p) == 0, "acyclic: atom in no URF");
    smiles_graph_free(g);
}

/* Old code leaked ring_pool when no ring was recorded (C34: ring > 32 atoms).
 * Under ASan the leak fails this binary at exit. */
static void test_no_leak_on_large_ring(void) {
    SmilesGraph* g = smiles_parse_ex("C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1", SMILES_PARSE_DETECT_RINGS);
    RT_CHECK(g != NULL, "C34 parses");
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Ring perception: public API ===\n");
    test_api_null_and_acyclic();
    test_no_leak_on_large_ring();
    printf(rt_failures ? "  %d failure(s)\n" : "  all ring API tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
