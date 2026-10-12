/* Atom-permutation invariance of URFs, relevant-cycle counts, smallest rings
 * and SSSR sizes; SSSR atom sets must match when WL separates every atom. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

static int cmp_str(const void* a, const void* b) {
    return strcmp(*(const char* const*)a, *(const char* const*)b);
}

/* Canonical text of the ring data of g with atoms renamed by map (map[i] =
 * name of atom i). Sets are sorted, so equal text == equal sets. */
static char* ring_signature(const SmilesGraph* g, const int* map, bool with_sssr_atoms) {
    size_t cap = 1 << 16, len = 0;
    char* out = (char*)malloc(cap);
    int n = g->num_atoms, U = smiles_urf_count(g);
    char** items = (char**)malloc(((size_t)U + 1) * sizeof(char*));
    for (int u = 0; u < U; u++) {
        const int* a; const int* b;
        int na = smiles_urf_atoms(g, u, &a), nb = smiles_urf_bonds(g, u, &b);
        int* aa = (int*)malloc(((size_t)na + 1) * sizeof(int));
        int* bb = (int*)malloc(((size_t)nb + 1) * sizeof(int));
        for (int i = 0; i < na; i++) aa[i] = map[a[i]];
        for (int i = 0; i < nb; i++) {
            int s = b[i], u0 = smiles__ring_slot_src(g, s), v0 = g->col_indices[s];
            int x = map[u0], y = map[v0];
            bb[i] = x < y ? x * n + y : y * n + x;
        }
        qsort(aa, (size_t)na, sizeof(int), rt_cmp_int);
        qsort(bb, (size_t)nb, sizeof(int), rt_cmp_int);
        size_t ic = 64 + 12 * ((size_t)na + (size_t)nb);
        items[u] = (char*)malloc(ic);
        int w = snprintf(items[u], ic, "%d:%.0f:", smiles_urf_size(g, u), smiles_urf_cycle_count(g, u));
        for (int i = 0; i < na; i++) w += snprintf(items[u] + w, ic - (size_t)w, "%d,", aa[i]);
        w += snprintf(items[u] + w, ic - (size_t)w, "|");
        for (int i = 0; i < nb; i++) w += snprintf(items[u] + w, ic - (size_t)w, "%d,", bb[i]);
        free(aa); free(bb);
    }
    qsort(items, (size_t)U, sizeof(char*), cmp_str);
    for (int u = 0; u < U; u++) {
        size_t l = strlen(items[u]);
        while (len + l + 2 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        memcpy(out + len, items[u], l); len += l; out[len++] = ';';
        free(items[u]);
    }
    free(items);
    int* mr = (int*)malloc(((size_t)n + 1) * sizeof(int));
    for (int i = 0; i < n; i++) mr[map[i]] = smiles_atom_smallest_ring(g, i);
    for (int i = 0; i < n; i++) {
        while (len + 16 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        len += (size_t)snprintf(out + len, cap - len, "%d,", mr[i]);
    }
    free(mr);
    int* sizes = (int*)malloc(((size_t)g->ring_count + 1) * sizeof(int));
    for (int r = 0; r < g->ring_count; r++) sizes[r] = g->ring_sizes[r];
    qsort(sizes, (size_t)g->ring_count, sizeof(int), rt_cmp_int);
    for (int r = 0; r < g->ring_count; r++) {
        while (len + 16 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
        len += (size_t)snprintf(out + len, cap - len, "s%d,", sizes[r]);
    }
    free(sizes);
    if (with_sssr_atoms) {
        char** rings = (char**)malloc(((size_t)g->ring_count + 1) * sizeof(char*));
        for (int r = 0; r < g->ring_count; r++) {
            int sz = g->ring_sizes[r];
            int* aa = (int*)malloc((size_t)sz * sizeof(int));
            for (int i = 0; i < sz; i++) aa[i] = map[g->ring_atoms[r][i]];
            qsort(aa, (size_t)sz, sizeof(int), rt_cmp_int);
            rings[r] = (char*)malloc(12 * (size_t)sz + 4);
            int w = 0;
            for (int i = 0; i < sz; i++) w += snprintf(rings[r] + w, 12 * (size_t)sz + 4 - (size_t)w, "%d.", aa[i]);
            free(aa);
        }
        qsort(rings, (size_t)g->ring_count, sizeof(char*), cmp_str);
        for (int r = 0; r < g->ring_count; r++) {
            size_t l = strlen(rings[r]);
            while (len + l + 2 > cap) { cap *= 2; out = (char*)realloc(out, cap); }
            memcpy(out + len, rings[r], l); len += l; out[len++] = '/';
            free(rings[r]);
        }
        free(rings);
    }
    out[len] = '\0';
    return out;
}

/* Judge discreteness from the ranks smiles_detect_rings actually used:
 * atom_rank NULL means every ring system is a single cycle, so the SSSR is
 * unique and its atom sets can be compared; otherwise the SSSR is canonical
 * only if every atom received a distinct rank. */
static bool wl_discrete(const SmilesGraph* g) {
    int n = g->num_atoms;
    if (!g->ring_info || !g->ring_info->atom_rank) return true;
    int maxr = -1;
    for (int i = 0; i < n; i++) if (g->ring_info->atom_rank[i] > maxr) maxr = g->ring_info->atom_rank[i];
    return maxr == n - 1;
}

static int checked = 0;

static void check_molecule(const char* smi, int perms, unsigned* seed) {
    SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_DETECT_RINGS);
    if (!g || g->ring_count == 0) { smiles_graph_free(g); return; }
    int n = g->num_atoms;
    int* id = (int*)malloc((size_t)n * sizeof(int));
    int* perm = (int*)malloc((size_t)n * sizeof(int));
    int* inv = (int*)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) id[i] = i;
    bool discrete = wl_discrete(g);
    char* ref = ring_signature(g, id, discrete);
    for (int t = 0; t < perms; t++) {
        for (int i = 0; i < n; i++) perm[i] = i;
        rt_shuffle(perm, n, seed);
        SmilesGraph* h = rt_permute(g, perm);
        RT_CHECK(smiles_detect_rings(h), "%s: detect on permutation", smi);
        for (int i = 0; i < n; i++) inv[perm[i]] = i;   /* h atom j corresponds to g atom inv[j] */
        char* sig = ring_signature(h, inv, discrete);
        RT_CHECK(strcmp(ref, sig) == 0, "%s: ring data changes under permutation %d", smi, t);
        free(sig);
        smiles_graph_free(h);
    }
    checked++;
    free(ref); free(id); free(perm); free(inv);
    smiles_graph_free(g);
}

int main(void) {
    printf("=== Ring perception: permutation invariance ===\n");
    const char* env = getenv("RING_INVARIANCE_PERMS");
    int perms = env ? atoi(env) : 3;
    unsigned seed = 20261011u;
    for (int c = 0; c < RT_TABLE_LEN; c++) check_molecule(RT_TABLE[c].smiles, 20, &seed);
    FILE* f = fopen("benchmarks/datasets/chembl/chembl_small_10k.csv", "r");
    RT_CHECK(f != NULL, "open ChEMBL sample");
    if (f) {
        char line[1 << 14];
        if (!fgets(line, sizeof line, f)) line[0] = '\0';   /* header */
        while (fgets(line, sizeof line, f)) {
            char* s = strchr(line, ',');
            if (!s) continue;
            s++;
            char* e = strchr(s, ',');
            if (e) *e = '\0';
            check_molecule(s, perms, &seed);
        }
        fclose(f);
    }
    printf("  molecules with rings checked: %d (%d permutations each)\n", checked, perms);
    printf(rt_failures ? "  %d failure(s)\n" : "  invariance holds\n", rt_failures);
    return rt_failures == 0 ? 0 : 1;
}
