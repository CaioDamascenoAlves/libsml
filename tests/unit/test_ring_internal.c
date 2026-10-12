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
    RT_CHECK(smiles__ring_wl_ranks(g, 0, rank), "wl ok");
    for (int i = 0; i < 6; i++) RT_CHECK(rank[i] == 0, "benzene atom %d rank %d", i, rank[i]);
    smiles_graph_free(g);
}

static void test_wl_toluene_classes(void) {
    SmilesGraph* g = parse0("Cc1ccccc1");   /* 0 methyl, 1 ipso, 2/6 ortho, 3/5 meta, 4 para */
    int r[7];
    RT_CHECK(smiles__ring_wl_ranks(g, 0, r), "wl ok");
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
    RT_CHECK(smiles__ring_wl_ranks(g, 0, r1) && smiles__ring_wl_ranks(h, 0, r2), "wl ok");
    for (int i = 0; i < n; i++) RT_CHECK(r1[i] == r2[perm[i]], "rank of atom %d invariant", i);
    smiles_graph_free(g);
    smiles_graph_free(h);
}

static SmilesRingSystems systems_of(const SmilesGraph* g) {
    SmilesRingSystems s;
    int* twin = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    smiles__ring_twins(g, twin);
    if (!smiles__ring_decompose(g, twin, &s)) s.num_systems = -1;
    free(twin);
    return s;
}

static int system_size(const SmilesRingSystems* s, int i) {
    return s->edge_ptr[i + 1] - s->edge_ptr[i];
}

static void test_decompose_cases(void) {
    struct { const char* smi; int nsys; int sizes[4]; } cases[] = {
        {"CCO", 0, {0}},
        {"c1ccc2ccccc2c1", 1, {11}},
        {"c1ccccc1-c1ccccc1", 2, {6, 6}},
        {"C1CCC2(C1)CCCCC2", 2, {5, 6}},
        {"CC1CC1", 1, {3}},
    };
    for (int c = 0; c < 5; c++) {
        SmilesGraph* g = smiles_parse_ex(cases[c].smi, SMILES_PARSE_SYNTAX_ONLY);
        SmilesRingSystems s = systems_of(g);
        RT_CHECK(s.num_systems == cases[c].nsys, "%s: %d systems (expected %d)",
                 cases[c].smi, s.num_systems, cases[c].nsys);
        if (s.num_systems == cases[c].nsys) {
            int got[4];
            for (int i = 0; i < s.num_systems; i++) got[i] = system_size(&s, i);
            qsort(got, (size_t)s.num_systems, sizeof(int), rt_cmp_int);
            for (int i = 0; i < s.num_systems; i++)
                RT_CHECK(got[i] == cases[c].sizes[i], "%s: system %d has %d edges", cases[c].smi, i, got[i]);
        }
        smiles__ring_systems_free(&s);
        smiles_graph_free(g);
    }
}

/* 100000-atom ring and chain: recursion depth would overflow the stack. */
static void test_decompose_no_recursion(void) {
    int n = 100000;
    char* smi = (char*)malloc((size_t)n + 8);
    smi[0] = 'C'; smi[1] = '1';
    memset(smi + 2, 'C', (size_t)(n - 2));
    smi[n] = 'C'; smi[n + 1] = '1'; smi[n + 2] = '\0';
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    RT_CHECK(g && g->num_atoms == n, "giant ring parses");
    SmilesRingSystems s = systems_of(g);
    RT_CHECK(s.num_systems == 1 && system_size(&s, 0) == n, "giant ring is one system of %d edges", n);
    smiles__ring_systems_free(&s);
    smiles_graph_free(g);

    memset(smi, 'C', (size_t)n);
    smi[n] = '\0';
    g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    s = systems_of(g);
    RT_CHECK(s.num_systems == 0, "giant chain has no ring system");
    smiles__ring_systems_free(&s);
    smiles_graph_free(g);
    free(smi);
}

static void test_is_simple(void) {
    int tu[3] = {0, 1, 2}, tv[3] = {1, 2, 0};
    SmilesGraph* tri = rt_graph_from_edges(3, 3, tu, tv);
    RT_CHECK(smiles__ring_is_simple(tri), "triangle is simple");
    int du[2] = {0, 0}, dv[2] = {1, 1};
    SmilesGraph* dup = rt_graph_from_edges(2, 2, du, dv);
    RT_CHECK(!smiles__ring_is_simple(dup), "duplicate edge detected");
    int lu[1] = {0}, lv[1] = {0};
    SmilesGraph* loop = rt_graph_from_edges(1, 1, lu, lv);
    RT_CHECK(!smiles__ring_is_simple(loop), "self-loop detected");
    smiles_graph_free(tri); smiles_graph_free(dup); smiles_graph_free(loop);
}

static void test_slot_src_and_components(void) {
    SmilesGraph* g = smiles_parse_ex("CC.C1CC1.O", SMILES_PARSE_SYNTAX_ONLY);
    for (int u = 0; u < g->num_atoms; u++)
        for (int e = g->row_ptr[u]; e < g->row_ptr[u + 1]; e++)
            RT_CHECK(smiles__ring_slot_src(g, e) == u, "slot %d belongs to atom %d", e, u);
    RT_CHECK(smiles__ring_components(g) == 3, "three components");
    smiles_graph_free(g);
}

/* Sum over all systems of a molecule using the internal solver (nu = 1
 * systems counted directly), so totals match the public-API table. */
static bool solve_totals(const char* smi, int* nu_out, int* rc_out, int* urf_out, int* sssr, int* nsssr) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
    if (!g) return false;
    int n = g->num_atoms;
    int* twin = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* rank = (int*)malloc((size_t)n * sizeof(int));
    int* loc = (int*)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) loc[i] = -1;
    smiles__ring_twins(g, twin);
    SmilesRingSystems s;
    bool ok = smiles__ring_decompose(g, twin, &s) && smiles__ring_wl_ranks(g, 0, rank);
    int nu_t = 0, urf_t = 0, k = 0;
    double rc_t = 0;
    for (int i = 0; ok && i < s.num_systems; i++) {
        SmilesRingLocal L;
        int m = s.edge_ptr[i + 1] - s.edge_ptr[i];
        ok = smiles__ring_local_build(g, s.edges + s.edge_ptr[i], m, rank, loc, &L);
        if (!ok) break;
        int nu = m - L.n + 1;
        nu_t += nu;
        if (nu == 1) {
            rc_t += 1; urf_t += 1; sssr[k++] = m;
        } else {
            SmilesRingSolution S;
            ok = smiles__ring_solve(&L, nu, rank, &S);
            if (ok) {
                urf_t += S.num_urfs;
                for (int f = 0; f < S.nfam; f++) if (S.fam[f].urf >= 0) rc_t += S.fam[f].rc;
                for (int j = 0; j < S.nsssr; j++) sssr[k++] = S.fam[S.sssr[j]].weight;
                ok = (S.nsssr == nu);
                smiles__ring_solution_free(&S);
            }
        }
        smiles__ring_local_free(&L);
    }
    qsort(sssr, (size_t)k, sizeof(int), rt_cmp_int);
    *nu_out = nu_t; *rc_out = (int)rc_t; *urf_out = urf_t; *nsssr = k;
    smiles__ring_systems_free(&s);
    free(twin); free(rank); free(loc);
    smiles_graph_free(g);
    return ok;
}

static void test_solver_table(void) {
    for (int c = 0; c < RT_TABLE_LEN; c++) {
        const RtCase* t = &RT_TABLE[c];
        int nu, rc, urf, sssr[64], ns;
        bool ok = solve_totals(t->smiles, &nu, &rc, &urf, sssr, &ns);
        RT_CHECK(ok, "%s: solver ok", t->name);
        if (!ok) continue;
        RT_CHECK(nu == t->nu, "%s: nu %d (expected %d)", t->name, nu, t->nu);
        RT_CHECK(rc == t->rc, "%s: relevant cycles %d (expected %d)", t->name, rc, t->rc);
        RT_CHECK(urf == t->urf, "%s: URFs %d (expected %d)", t->name, urf, t->urf);
        RT_CHECK(ns == t->nu && memcmp(sssr, t->sssr, (size_t)ns * sizeof(int)) == 0,
                 "%s: SSSR sizes", t->name);
    }
}

int main(void) {
    printf("=== Ring perception: internals ===\n");
    test_sort_stable();
    test_wl_benzene_single_class();
    test_wl_toluene_classes();
    test_wl_permutation_invariant();
    test_is_simple();
    test_slot_src_and_components();
    test_decompose_cases();
    test_decompose_no_recursion();
    test_solver_table();
    printf(rt_failures ? "  %d failure(s)\n" : "  all internal ring tests passed\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
