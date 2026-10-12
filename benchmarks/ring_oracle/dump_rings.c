/* Ring oracle dump: libsml ring data + an independent Horton/GF(2) minimum
 * cycle basis, one molecule per line (see README.md for the format). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

#define MAXV 400

/* Element symbol per SmilesAtomType, in enum order. SMILES_ATOM_UNKNOWN is
 * what the parser assigns to bracket hydrogen ([H], [2H]); it is dumped as "?"
 * and compare_rdl.py accepts it only against RDKit's "H". */
static const char* const ELEMENT[] = {
    "C", "N", "O", "S", "P", "F", "Cl", "Br", "I", "Si", "As", "Se", "B", "Zn", "Al",
    "Hg", "Sn", "Cr", "Au", "Fe", "Co", "Ni", "Sb", "In", "Cd", "Ti", "Pt", "Cu", "Zr",
    "Ba", "Ca", "Na", "Bi", "V", "Nd", "Ga", "Gd", "Pd", "Yb", "Dy", "Pb", "Mn", "Tl",
    "Mo", "Be", "Ge", "Te", "Ag", "K", "Li", "Mg", "At", "Ar", "Ra", "Cs", "He", "Xe",
    "Sr", "Rb", "Kr", "?"
};
typedef char element_table_covers_every_atom_type[
    (sizeof ELEMENT / sizeof ELEMENT[0] == (size_t)SMILES_ATOM_UNKNOWN + 1) ? 1 : -1];

typedef struct { int len; uint64_t* bits; } Cand;
static int cmp_int(const void* a, const void* b) { int x = *(const int*)a, y = *(const int*)b; return (x > y) - (x < y); }
static int cmp_cand(const void* a, const void* b) { return ((const Cand*)a)->len - ((const Cand*)b)->len; }

/* Horton candidates + greedy GF(2): sorted MCB sizes into out; returns count or -1 (skipped). */
static int horton_mcb(const SmilesGraph* g, int* out) {
    int V = g->num_atoms;
    if (V > MAXV) return -1;
    int E = 0;
    int* eid = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* eu = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    int* ev = (int*)malloc((size_t)(g->num_edges + 1) * sizeof(int));
    for (int u = 0; u < V; u++)
        for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++)
            if (u < g->col_indices[k]) { eu[E] = u; ev[E] = g->col_indices[k]; eid[k] = E++; }
    for (int u = 0; u < V; u++)
        for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) {
            int v = g->col_indices[k];
            if (u > v) for (int j = g->row_ptr[v]; j < g->row_ptr[v + 1]; j++)
                if (g->col_indices[j] == u) { eid[k] = eid[j]; break; }
        }
    int comps = 0;
    int* comp = (int*)malloc((size_t)V * sizeof(int));
    int* st = (int*)malloc((size_t)V * sizeof(int));
    for (int i = 0; i < V; i++) comp[i] = -1;
    for (int s = 0; s < V; s++) if (comp[s] < 0) {
        int sp = 0; st[sp++] = s; comp[s] = comps;
        while (sp) { int u = st[--sp];
            for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) { int v = g->col_indices[k];
                if (comp[v] < 0) { comp[v] = comps; st[sp++] = v; } } }
        comps++;
    }
    int R = E - V + comps, got = 0;
    if (R > 0) {
        int W = (E + 63) / 64;
        size_t ncap = (size_t)V * (size_t)E + 1;
        Cand* cs = (Cand*)malloc(ncap * sizeof(Cand));
        uint64_t* pool = (uint64_t*)calloc(ncap * (size_t)W, sizeof(uint64_t));
        int* dist = (int*)malloc((size_t)V * sizeof(int));
        int* par = (int*)malloc((size_t)V * sizeof(int));
        int* pedge = (int*)malloc((size_t)V * sizeof(int));
        int* q = (int*)malloc((size_t)V * sizeof(int));
        char* onx = (char*)malloc((size_t)V);
        size_t n = 0;
        for (int r = 0; r < V; r++) {
            int h = 0, t = 0;
            for (int i = 0; i < V; i++) dist[i] = -1;
            dist[r] = 0; par[r] = -1; pedge[r] = -1; q[t++] = r;
            while (h < t) { int u = q[h++];
                for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) { int v = g->col_indices[k];
                    if (dist[v] < 0) { dist[v] = dist[u] + 1; par[v] = u; pedge[v] = eid[k]; q[t++] = v; } } }
            for (int e = 0; e < E; e++) {
                int x = eu[e], y = ev[e];
                if (dist[x] < 0 || pedge[x] == e || pedge[y] == e) continue;
                memset(onx, 0, (size_t)V);
                for (int a = x; a != -1; a = par[a]) onx[a] = 1;
                int ok = 1;
                for (int b = y; b != r; b = par[b]) if (onx[b]) { ok = 0; break; }
                if (!ok) continue;
                uint64_t* bits = pool + n * (size_t)W;
                bits[e / 64] |= 1ULL << (e % 64);
                for (int a = x; a != r; a = par[a]) bits[pedge[a] / 64] ^= 1ULL << (pedge[a] % 64);
                for (int b = y; b != r; b = par[b]) bits[pedge[b] / 64] ^= 1ULL << (pedge[b] % 64);
                cs[n].len = dist[x] + dist[y] + 1; cs[n].bits = bits; n++;
            }
        }
        qsort(cs, n, sizeof(Cand), cmp_cand);
        uint64_t* basis = (uint64_t*)calloc((size_t)R * (size_t)W, sizeof(uint64_t));
        int* piv = (int*)malloc((size_t)R * sizeof(int));
        uint64_t* tmp = (uint64_t*)malloc((size_t)W * sizeof(uint64_t));
        for (size_t i = 0; i < n && got < R; i++) {
            memcpy(tmp, cs[i].bits, (size_t)W * sizeof(uint64_t));
            for (int b = 0; b < got; b++)
                if (tmp[piv[b] / 64] >> (piv[b] % 64) & 1)
                    for (int w = 0; w < W; w++) tmp[w] ^= basis[(size_t)b * (size_t)W + (size_t)w];
            int p = -1;
            for (int w = 0; w < W && p < 0; w++) if (tmp[w]) p = w * 64 + __builtin_ctzll(tmp[w]);
            if (p < 0) continue;
            for (int b = 0; b < got; b++)
                if (basis[(size_t)b * (size_t)W + (size_t)(p / 64)] >> (p % 64) & 1)
                    for (int w = 0; w < W; w++) basis[(size_t)b * (size_t)W + (size_t)w] ^= tmp[w];
            memcpy(basis + (size_t)got * (size_t)W, tmp, (size_t)W * sizeof(uint64_t));
            piv[got] = p; out[got] = cs[i].len; got++;
        }
        free(cs); free(pool); free(dist); free(par); free(pedge); free(q); free(onx);
        free(basis); free(piv); free(tmp);
    }
    free(eid); free(eu); free(ev); free(comp); free(st);
    qsort(out, (size_t)got, sizeof(int), cmp_int);
    return got;
}

int main(void) {
    static char line[1 << 16];
    static int mcb[4096];
    long idx = -1;
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n\t ")] = 0;
        idx++;
        if (!line[0]) continue;
        SmilesGraph* g = smiles_parse_ex(line, SMILES_PARSE_DETECT_RINGS);
        if (!g) { printf("%ld\tparse_error\n", idx); continue; }
        int U = smiles_urf_count(g);
        double rc = 0;
        for (int u = 0; u < U; u++) rc += smiles_urf_cycle_count(g, u);
        printf("%ld\tok\t%d\t%d\t%.0f\t", idx, g->ring_count, U, rc);
        int* sz = (int*)malloc(((size_t)g->ring_count + 1) * sizeof(int));
        for (int r = 0; r < g->ring_count; r++) sz[r] = g->ring_sizes[r];
        qsort(sz, (size_t)g->ring_count, sizeof(int), cmp_int);
        for (int r = 0; r < g->ring_count; r++) printf("%s%d", r ? "," : "", sz[r]);
        free(sz);
        printf("\t");
        for (int u = 0; u < U; u++) {
            const int* a; int na = smiles_urf_atoms(g, u, &a);
            printf("%s", u ? ";" : "");
            for (int i = 0; i < na; i++) printf("%s%d", i ? "," : "", a[i]);
        }
        printf("\t");
        for (int u = 0; u < U; u++) {
            const int* b; int nb = smiles_urf_bonds(g, u, &b);
            printf("%s", u ? ";" : "");
            for (int i = 0; i < nb; i++) {
                int s = b[i], x = smiles__ring_slot_src(g, s), y = g->col_indices[s];
                printf("%s%d-%d", i ? "," : "", x < y ? x : y, x < y ? y : x);
            }
        }
        printf("\t");
        int k = horton_mcb(g, mcb);
        if (k < 0) printf("skip");
        else for (int i = 0; i < k; i++) printf("%s%d", i ? "," : "", mcb[i]);
        printf("\t%d\t", g->num_atoms);
        for (int i = 0; i < g->num_atoms; i++) {
            unsigned t = (unsigned)g->atoms[i].type;
            printf("%s%s", i ? "," : "", t <= (unsigned)SMILES_ATOM_UNKNOWN ? ELEMENT[t] : "?");
        }
        printf("\n");
        smiles_graph_free(g);
    }
    return 0;
}
