/* Public ring-perception API: SSSR, Unique Ring Families, smallest rings. */
#include <stdio.h>
#include <math.h>
#include <limits.h>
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

static void test_table_public(void) {
    for (int c = 0; c < RT_TABLE_LEN; c++) {
        const RtCase* t = &RT_TABLE[c];
        SmilesGraph* g = smiles_parse_ex(t->smiles, SMILES_PARSE_DETECT_RINGS);
        RT_CHECK(g != NULL, "%s parses", t->name);
        if (!g) continue;
        RT_CHECK(g->ring_count == t->nu, "%s: ring_count %d (expected %d)", t->name, g->ring_count, t->nu);
        int sizes[64];
        for (int i = 0; i < g->ring_count && i < 64; i++) {
            sizes[i] = g->ring_sizes[i];
            RT_CHECK(rt_is_ordered_cycle(g, g->ring_atoms[i], g->ring_sizes[i]),
                     "%s: SSSR ring %d is an ordered cycle", t->name, i);
        }
        qsort(sizes, (size_t)g->ring_count, sizeof(int), rt_cmp_int);
        RT_CHECK(g->ring_count == t->nu && memcmp(sizes, t->sssr, (size_t)t->nu * sizeof(int)) == 0,
                 "%s: SSSR sizes", t->name);
        RT_CHECK(smiles_urf_count(g) == t->urf, "%s: %d URFs (expected %d)", t->name, smiles_urf_count(g), t->urf);
        double rc = 0;
        for (int u = 0; u < smiles_urf_count(g); u++) {
            const int* a; const int* b;
            int na = smiles_urf_atoms(g, u, &a), nb = smiles_urf_bonds(g, u, &b);
            RT_CHECK(na >= smiles_urf_size(g, u) && nb >= smiles_urf_size(g, u), "%s: URF %d covers a ring", t->name, u);
            for (int i = 1; i < na; i++) RT_CHECK(a[i - 1] < a[i], "%s: URF atoms ascending", t->name);
            rc += smiles_urf_cycle_count(g, u);
        }
        RT_CHECK((int)rc == t->rc, "%s: %d relevant cycles (expected %d)", t->name, (int)rc, t->rc);
        smiles_graph_free(g);
    }
}

static SmilesGraph* rings_of(const char* smi) {
    return smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
}

static void test_smallest_rings(void) {
    SmilesGraph* g = rings_of("c1ccc2ccccc2c1");
    for (int i = 0; i < 10; i++) RT_CHECK(smiles_atom_smallest_ring(g, i) == 6, "naphthalene atom %d in a 6-ring", i);
    RT_CHECK(smiles_bond_smallest_ring(g, 3, 8) == 6, "naphthalene fusion bond");
    smiles_graph_free(g);

    g = rings_of("C1Cc2ccc(cc2)CCc2ccc1cc2");
    RT_CHECK(smiles_atom_smallest_ring(g, 0) == 12, "paracyclophane CH2 in a 12-ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 2) == 6, "paracyclophane aromatic atom in a 6-ring");
    smiles_graph_free(g);

    g = rings_of("C1CCC2(C1)CCCCC2");
    const int* urfs;
    RT_CHECK(smiles_atom_smallest_ring(g, 3) == 5, "spiro atom smallest ring 5");
    RT_CHECK(smiles_atom_urfs(g, 3, &urfs) == 2, "spiro atom in two URFs");
    RT_CHECK(smiles_atom_smallest_ring(g, 5) == 6, "cyclohexane atom smallest ring 6");
    smiles_graph_free(g);

    g = rings_of("CC1CC1");
    RT_CHECK(smiles_atom_smallest_ring(g, 0) == 0, "methyl not in ring");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 1) == 0, "exocyclic bond is a bridge");
    RT_CHECK(smiles_bond_smallest_ring(g, 1, 2) == 3, "ring bond in a 3-ring");
    RT_CHECK(smiles_bond_smallest_ring(g, 0, 2) == -1, "not bonded");
    smiles_graph_free(g);

    g = rings_of("C1CC2CCC1CC2");
    RT_CHECK(smiles_atom_urfs(g, 2, &urfs) == 3, "bicyclooctane bridgehead in all three URFs");
    smiles_graph_free(g);
}

static void test_idempotent(void) {
    SmilesGraph* g = rings_of("C1CC2CCC1CC2");
    RT_CHECK(smiles_detect_rings(g) && smiles_detect_rings(g), "detect twice");
    RT_CHECK(g->ring_count == 2 && smiles_urf_count(g) == 3, "same result after re-detection");
    smiles_graph_free(g);
}

static void test_giant_ring_and_fragments(void) {
    int n = 100000;
    char* smi = (char*)malloc((size_t)n + 8);
    smi[0] = 'C'; smi[1] = '1';
    memset(smi + 2, 'C', (size_t)(n - 2));
    smi[n] = 'C'; smi[n + 1] = '1'; smi[n + 2] = '\0';
    SmilesGraph* g = rings_of(smi);
    RT_CHECK(g && g->ring_count == 1 && g->ring_sizes[0] == n, "100000-atom ring");
    RT_CHECK(smiles_atom_smallest_ring(g, 50000) == n, "giant ring membership");
    smiles_graph_free(g);
    free(smi);
    g = rings_of("c1ccccc1.C1CC1.CCO");
    RT_CHECK(g && g->ring_count == 2 && smiles_urf_count(g) == 2, "two fragments with rings");
    RT_CHECK(smiles_atom_smallest_ring(g, 10) == 0, "ethanol atom acyclic");
    smiles_graph_free(g);
}

typedef struct { const SmilesGraph* g; int count; int size; bool ordered; } EnumCheck;

static bool enum_cb(const int* atoms, int size, void* ctx) {
    EnumCheck* c = (EnumCheck*)ctx;
    c->count++;
    if (size != c->size || !rt_is_ordered_cycle(c->g, atoms, size)) c->ordered = false;
    return true;
}

static void test_enumeration(void) {
    SmilesGraph* g = rings_of("C1Cc2ccc(cc2)CCc2ccc1cc2");
    int big = -1;
    for (int u = 0; u < smiles_urf_count(g); u++) if (smiles_urf_size(g, u) == 12) big = u;
    RT_CHECK(big >= 0 && smiles_urf_cycle_count(g, big) == 4.0, "paracyclophane 12-ring URF has 4 cycles");
    EnumCheck c = { g, 0, 12, true };
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 100, enum_cb, &c) == 4 && c.count == 4 && c.ordered,
             "enumerates 4 ordered 12-cycles");
    c.count = 0;
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 4, enum_cb, &c) == 4, "cap equal to count is not truncation");
    c.count = 0;
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 2, enum_cb, &c) == -1 && c.count == 2, "cap 2 truncates");
    RT_CHECK(smiles_urf_enumerate_cycles(g, 99, 10, enum_cb, &c) == -2, "invalid URF");
    RT_CHECK(smiles_urf_enumerate_cycles(NULL, 0, 10, enum_cb, &c) == -2, "NULL graph");
    smiles_graph_free(g);
    g = rings_of("C1CCCCC1");
    c.count = 0; c.size = 6; c.g = g; c.ordered = true;
    RT_CHECK(smiles_urf_enumerate_cycles(g, 0, 10, enum_cb, &c) == 1 && c.ordered, "single ring enumerates itself");
    smiles_graph_free(g);
}

typedef struct { const SmilesGraph* g; int count; int stop_after; bool ordered; } StopCheck;

/* Counts cycles, checks they are ordered, and asks to stop after stop_after (0 = never). */
static bool stop_cb(const int* atoms, int size, void* ctx) {
    StopCheck* c = (StopCheck*)ctx;
    c->count++;
    if (!rt_is_ordered_cycle(c->g, atoms, size)) c->ordered = false;
    return c->stop_after == 0 || c->count < c->stop_after;
}

static void test_enumeration_contract(void) {
    SmilesGraph* g = rings_of("C1Cc2ccc(cc2)CCc2ccc1cc2");
    int big = -1;
    for (int u = 0; u < smiles_urf_count(g); u++) if (smiles_urf_size(g, u) == 12) big = u;
    StopCheck c = { g, 0, 1, true };
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 100, stop_cb, &c) == -1 && c.count == 1,
             "callback stop after first cycle -> -1, 1 delivered");
    c.count = 0; c.stop_after = 0;
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 0, stop_cb, &c) == -1 && c.count == 0,
             "max_cycles 0 on non-empty URF -> -1, 0 delivered");
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, -1, stop_cb, &c) == -2, "max_cycles < 0 -> -2");
    RT_CHECK(smiles_urf_enumerate_cycles(g, big, 10, NULL, &c) == -2, "NULL callback -> -2");
    smiles_graph_free(g);
    g = rings_of("CCO");
    RT_CHECK(g != NULL && smiles_urf_enumerate_cycles(g, 0, 10, stop_cb, &c) == -2, "acyclic graph urf 0 -> -2");
    smiles_graph_free(g);

    /* [10]cycloparaphenylene: ten 6-rings, ring i atoms 6i..6i+5, para atom 6i+3
     * bonded to 6(i+1). Macrocycle URF: 2^10 = 1024 relevant 40-cycles (RDKit
     * 2025.09.3 NumRelevantCycles = 1034 = 10 hexagons + 1024). */
    enum { CPP = 10 };
    int eu[7 * CPP], ev[7 * CPP], k = 0;
    for (int i = 0; i < CPP; i++) {
        for (int j = 0; j < 6; j++) { eu[k] = 6 * i + j; ev[k] = 6 * i + (j + 1) % 6; k++; }
        eu[k] = 6 * i + 3; ev[k] = 6 * ((i + 1) % CPP); k++;
    }
    g = rt_graph_from_edges(6 * CPP, k, eu, ev);
    RT_CHECK(smiles_detect_rings(g), "[10]CPP detect_rings");
    int macro = -1;
    double total = 0;
    for (int u = 0; u < smiles_urf_count(g); u++) {
        total += smiles_urf_cycle_count(g, u);
        if (smiles_urf_size(g, u) == 4 * CPP) macro = u;
    }
    RT_CHECK(macro >= 0 && smiles_urf_cycle_count(g, macro) == 1024.0 && total == 1034.0,
             "[10]CPP macrocycle URF has 1024 cycles, 1034 relevant in total");
    c.g = g; c.count = 0; c.stop_after = 0; c.ordered = true;
    int got = smiles_urf_enumerate_cycles(g, macro, INT_MAX, stop_cb, &c);
    RT_CHECK(got == 1024 && c.count == 1024 && (double)got == smiles_urf_cycle_count(g, macro) && c.ordered,
             "[10]CPP full enumeration: %d ordered cycles", got);
    c.count = 0; c.stop_after = 5;
    RT_CHECK(smiles_urf_enumerate_cycles(g, macro, INT_MAX, stop_cb, &c) == -1 && c.count == 5,
             "[10]CPP INT_MAX cap, callback stops after 5 -> -1, 5 delivered");
    smiles_graph_free(g);
}

/* Regression: WL refinement must not iterate to a global fixpoint over a long
 * acyclic tail (bounded by the largest nu >= 2 ring system). */
static void test_long_chain_with_bicycle(void) {
    const int tail = 20000;
    char* smi = (char*)malloc((size_t)tail + 11);
    RT_CHECK(smi != NULL, "allocate long-chain SMILES");
    if (!smi) return;
    memcpy(smi, "C1CC2CC1C2", 10);
    memset(smi + 10, 'C', (size_t)tail);
    smi[10 + tail] = '\0';
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    RT_CHECK(g != NULL, "bicycle + %d-carbon chain parses", tail);
    if (g) {
        RT_CHECK(smiles_detect_rings(g), "bicycle + long chain: detect ok");
        RT_CHECK(g->ring_count == 2, "bicycle + long chain: ring_count %d (expected 2)", g->ring_count);
        smiles_graph_free(g);
    }
    free(smi);
}

int main(void) {
    printf("=== Ring perception: public API ===\n");
    test_api_null_and_acyclic();
    test_no_leak_on_large_ring();
    test_table_public();
    test_smallest_rings();
    test_idempotent();
    test_giant_ring_and_fragments();
    test_enumeration();
    test_enumeration_contract();
    test_long_chain_with_bicycle();
    printf(rt_failures ? "  %d failure(s)\n" : "  all ring API tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
