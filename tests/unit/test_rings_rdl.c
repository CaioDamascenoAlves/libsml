/* Relevant cycles vs NAOMI ground truth on RingDecomposerLib's regression graphs. */
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include "ring_test_util.h"

typedef struct { int* keys; int n, cap; } KeyList;   /* each cycle = sorted edge keys */

static void key_add(KeyList* k, int v) {
    if (k->n == k->cap) { k->cap = k->cap ? 2 * k->cap : 64; k->keys = realloc(k->keys, (size_t)k->cap * sizeof(int)); }
    k->keys[k->n++] = v;
}

/* Cycles are stored as "size, key_1..key_size" with keys = u * V + v (u < v), sorted. */
typedef struct { KeyList list; int V; const SmilesGraph* g; } Collect;

static bool collect_cb(const int* atoms, int size, void* ctx) {
    Collect* c = (Collect*)ctx;
    int keys[4096];
    for (int i = 0; i < size; i++) {
        int a = atoms[i], b = atoms[(i + 1) % size];
        keys[i] = a < b ? a * c->V + b : b * c->V + a;
    }
    qsort(keys, (size_t)size, sizeof(int), rt_cmp_int);
    key_add(&c->list, size);
    for (int i = 0; i < size; i++) key_add(&c->list, keys[i]);
    return true;
}

/* Split a flat list into cycles and sort the cycles for set comparison. */
static int cmp_cycle(const void* a, const void* b) {
    const int* x = *(const int* const*)a;
    const int* y = *(const int* const*)b;
    if (x[0] != y[0]) return x[0] < y[0] ? -1 : 1;
    for (int i = 1; i <= x[0]; i++) if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
    return 0;
}

static int split(const KeyList* k, int*** out) {
    int cnt = 0;
    for (int i = 0; i < k->n; i += k->keys[i] + 1) cnt++;
    *out = (int**)malloc((size_t)(cnt + 1) * sizeof(int*));
    int c = 0;
    for (int i = 0; i < k->n; i += k->keys[i] + 1) (*out)[c++] = k->keys + i;
    qsort(*out, (size_t)cnt, sizeof(int*), cmp_cycle);
    return cnt;
}

static void run_file(const char* path) {
    FILE* f = fopen(path, "r");
    RT_CHECK(f != NULL, "open %s", path);
    if (!f) return;
    char line[256];
    int V = 0, E = 0, R = 0, ne = 0;
    int* eu = NULL; int* ev = NULL;
    KeyList truth = {0}; int cur_id = -1, cur_size = 0, cur_start = 0;
    while (fgets(line, sizeof line, f)) {
        int a, b, id, sz;
        if (sscanf(line, "p edge %d %d %d", &V, &E, &R) == 3) {
            eu = (int*)malloc((size_t)(E + 1) * sizeof(int));
            ev = (int*)malloc((size_t)(E + 1) * sizeof(int));
        } else if (sscanf(line, "e %d %d", &a, &b) == 2) {
            eu[ne] = a - 1; ev[ne] = b - 1; ne++;
        } else if (sscanf(line, "r %d %d %d %d", &id, &sz, &a, &b) == 4) {
            if (id != cur_id) {
                if (cur_id != -1) qsort(truth.keys + cur_start + 1, (size_t)cur_size, sizeof(int), rt_cmp_int);
                cur_id = id; cur_size = sz; cur_start = truth.n;
                key_add(&truth, sz);
            }
            a--; b--;
            key_add(&truth, a < b ? a * V + b : b * V + a);
        }
    }
    if (cur_id != -1) qsort(truth.keys + cur_start + 1, (size_t)cur_size, sizeof(int), rt_cmp_int);
    fclose(f);
    SmilesGraph* g = rt_graph_from_edges(V, ne, eu, ev);
    bool ok = smiles_detect_rings(g);
    RT_CHECK(ok, "%s: detect_rings", path);
    Collect c = { {0}, V, g };
    double total = 0;
    for (int u = 0; ok && u < smiles_urf_count(g); u++) {
        int got = smiles_urf_enumerate_cycles(g, u, 1000000, collect_cb, &c);
        RT_CHECK(got >= 0 && (double)got == smiles_urf_cycle_count(g, u),
                 "%s: URF %d enumerated %d of %.0f", path, u, got, smiles_urf_cycle_count(g, u));
        total += smiles_urf_cycle_count(g, u);
    }
    RT_CHECK((int)total == R, "%s: %d relevant cycles (NAOMI %d)", path, (int)total, R);
    int** A; int** B;
    int na = split(&c.list, &A), nb = split(&truth, &B);
    bool same = (na == nb);
    for (int i = 0; same && i < na; i++) same = cmp_cycle(&A[i], &B[i]) == 0;
    RT_CHECK(same, "%s: relevant cycle sets equal NAOMI", path);
    printf("  [%s] %s: V=%d E=%d relevant cycles=%d\n", same ? "OK" : "FAIL", path, V, ne, R);
    free(A); free(B); free(c.list.keys); free(truth.keys); free(eu); free(ev);
    smiles_graph_free(g);
}

int main(void) {
    printf("=== RingDecomposerLib regression graphs ===\n");
    char path[64];
    for (int i = 0; i < 26; i++) {
        snprintf(path, sizeof path, "tests/data/rdl/molecule_%02d_0.dimacs", i);
        run_file(path);
    }
    return rt_failures == 0 ? 0 : 1;
}
