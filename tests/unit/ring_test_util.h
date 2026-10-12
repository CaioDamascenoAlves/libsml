/* Shared helpers for the ring-perception suites. Include after
 * `#define SMILES_IMPLEMENTATION` + `#include "smiles.h"` (uses the
 * library's internal Edge, smiles_graph_alloc_arena and build_csr). */
#ifndef RING_TEST_UTIL_H
#define RING_TEST_UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Later suites use different subsets of the helpers below. */
#if defined(__GNUC__) || defined(__clang__)
#define RT_UNUSED __attribute__((unused))
#else
#define RT_UNUSED
#endif

static int rt_failures = 0;

#define RT_CHECK(cond, ...)                                  \
    do {                                                     \
        if (!(cond)) {                                       \
            rt_failures++;                                   \
            printf("  [FAIL] ");                             \
            printf(__VA_ARGS__);                             \
            printf("\n");                                    \
        }                                                    \
    } while (0)

static RT_UNUSED int rt_cmp_int(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static RT_UNUSED bool rt_bonded(const SmilesGraph* g, int a, int b) {
    for (int e = g->row_ptr[a]; e < g->row_ptr[a + 1]; e++) {
        if (g->col_indices[e] == b) return true;
    }
    return false;
}

/* True if atoms[0..size) are distinct and consecutive atoms (with wrap) are bonded. */
static RT_UNUSED bool rt_is_ordered_cycle(const SmilesGraph* g, const int* atoms, int size) {
    if (size < 3) return false;
    for (int i = 0; i < size; i++) {
        for (int j = i + 1; j < size; j++) {
            if (atoms[i] == atoms[j]) return false;
        }
        if (!rt_bonded(g, atoms[i], atoms[(i + 1) % size])) return false;
    }
    return true;
}

/* Graph from an undirected edge list (0-based); every atom is aliphatic C. */
static RT_UNUSED SmilesGraph* rt_graph_from_edges(int n, int m, const int* eu, const int* ev) {
    Edge* edges = (Edge*)malloc((size_t)(2 * m + 1) * sizeof(Edge));
    for (int k = 0; k < m; k++) {
        edges[2 * k].from = eu[k];
        edges[2 * k].to = ev[k];
        edges[2 * k].bond_type = SMILES_BOND_SINGLE;
        edges[2 * k].stereo = SMILES_BOND_STEREO_NONE;
        edges[2 * k + 1].from = ev[k];
        edges[2 * k + 1].to = eu[k];
        edges[2 * k + 1].bond_type = SMILES_BOND_SINGLE;
        edges[2 * k + 1].stereo = SMILES_BOND_STEREO_NONE;
    }
    SmilesGraph* g = smiles_graph_alloc_arena(n, 2 * m, NULL);
    for (int i = 0; i < n; i++) {
        memset(&g->atoms[i], 0, sizeof(SmilesAtom));
        g->atoms[i].type = SMILES_ATOM_C;
    }
    build_csr(g, edges, 2 * m, n);
    free(edges);
    return g;
}

/* Copy of g with atom i renamed perm[i]; CSR rows are rebuilt, so the
 * neighbour order changes as well. */
static RT_UNUSED SmilesGraph* rt_permute(const SmilesGraph* g, const int* perm) {
    int n = g->num_atoms, m2 = g->num_edges, k = 0;
    Edge* edges = (Edge*)malloc((size_t)(m2 + 1) * sizeof(Edge));
    for (int u = n - 1; u >= 0; u--) {
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++) {
            edges[k].from = perm[u];
            edges[k].to = perm[g->col_indices[e]];
            edges[k].bond_type = g->bond_types[e];
            edges[k].stereo = g->bond_stereos[e];
            k++;
        }
    }
    SmilesGraph* h = smiles_graph_alloc_arena(n, m2, NULL);
    for (int u = 0; u < n; u++) h->atoms[perm[u]] = g->atoms[u];
    build_csr(h, edges, m2, n);
    free(edges);
    return h;
}

static RT_UNUSED unsigned rt_rand(unsigned* s) {
    *s = *s * 1103515245u + 12345u;
    return (*s >> 8) & 0xffffffu;
}

static RT_UNUSED void rt_shuffle(int* a, int n, unsigned* seed) {
    for (int i = n - 1; i > 0; i--) {
        int j = (int)(rt_rand(seed) % (unsigned)(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

/* Ground truth (spec 8.1, reconfirmed 2026-10-11 with RDKit FindRingFamilies
 * and the Horton oracle): nu, total relevant cycles, URFs, sorted SSSR sizes. */
typedef struct {
    const char* name;
    const char* smiles;
    int nu, rc, urf;
    int sssr[32];
} RtCase;

static RT_UNUSED const RtCase RT_TABLE[] = {
    {"naphthalene", "c1ccc2ccccc2c1", 2, 2, 2, {6, 6}},
    {"anthracene", "c1ccc2cc3ccccc3cc2c1", 3, 3, 3, {6, 6, 6}},
    {"bicyclo[2.2.2]octane", "C1CC2CCC1CC2", 2, 3, 3, {6, 6}},
    {"adamantane", "C1C2CC3CC1CC(C2)C3", 3, 4, 4, {6, 6, 6}},
    {"twistane", "C1CC2CC3CC1C2CC3", 3, 4, 4, {5, 6, 6}},
    {"cubane", "C12C3C4C1C5C2C3C45", 5, 6, 6, {4, 4, 4, 4, 4}},
    {"[3]prismane", "C12C3C1C4C2C34", 4, 5, 5, {3, 3, 4, 4}},
    {"[5]prismane", "C12C3C4C5C1C6C2C3C4C56", 6, 7, 7, {4, 4, 4, 4, 4, 5}},
    {"porphine", "C1=CC2=NC1=CC3=CC=C(N3)C=C4C=CC(=N4)C=C5C=CC(=C2)N5", 5, 5, 5, {5, 5, 5, 5, 16}},
    {"[2.2.2]cryptand", "C1COCCOCCN2CCOCCOCCN1CCOCCOCC2", 2, 3, 3, {18, 18}},
    {"[2.2]paracyclophane", "C1Cc2ccc(cc2)CCc2ccc1cc2", 3, 6, 3, {6, 6, 12}},
    {"rdkit-9064", "c1ccc2c(c1)C3CC3C4CC5CC4CC25", 5, 6, 5, {3, 5, 5, 6, 8}},
    {"K4", "C12C3C1C23", 3, 4, 4, {3, 3, 3}},
    {"spiro[4.5]decane", "C1CCC2(C1)CCCCC2", 2, 2, 2, {5, 6}},
    {"cyclobutane-cyclophane", "C12CC(C2)CC3CC(C3)C1", 3, 6, 3, {4, 4, 8}},
    {"C34 macrocycle", "C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1", 1, 1, 1, {34}},
    {"dodecahedrane", "C12C3C4C5C1C6C7C2C8C3C9C4C1C5C6C2C7C8C9C12", 11, 12, 12,
        {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5}},
    {"C60", "C12=C3C4=C5C6=C1C7=C8C9=C1C%10=C%11C(=C29)C3=C2C3=C4C4=C5C5=C9C6=C7C6=C7C8=C1C1=C8C%10=C%10C%11=C2C2=C3C3=C4C4=C5C5=C%11C%12=C(C6=C95)C7=C1C1=C%12C5=C%11C4=C3C3=C5C(=C81)C%10=C23",
        31, 32, 32, {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
                     6, 6, 6, 6, 6, 6, 6, 6, 6}},
};
#define RT_TABLE_LEN ((int)(sizeof(RT_TABLE) / sizeof(RT_TABLE[0])))

#endif /* RING_TEST_UTIL_H */
