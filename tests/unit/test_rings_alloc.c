/* Allocation-failure injection: fail the k-th allocation inside
 * smiles_detect_rings for every k; it must return false, leave no ring data
 * and leak nothing (LeakSanitizer / Valgrind check the latter). */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

static long alloc_count = 0, fail_at = -1;
static bool counting = false;

static bool inject(void) {
    if (!counting) return false;
    return ++alloc_count == fail_at;
}
static void* t_malloc(size_t s) { return inject() ? NULL : malloc(s); }
static void* t_calloc(size_t n, size_t s) { return inject() ? NULL : calloc(n, s); }
static void* t_realloc(void* p, size_t s) { return inject() ? NULL : realloc(p, s); }

#define SMILES_MALLOC(sz)      t_malloc(sz)
#define SMILES_CALLOC(n, sz)   t_calloc((n), (sz))
#define SMILES_REALLOC(p, sz)  t_realloc((p), (sz))
#define SMILES_FREE(p)         free(p)
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"

static int failures = 0;

static void run(const char* smi) {
    int tried = 0;
    for (fail_at = 1;; fail_at++) {
        SmilesGraph* g = smiles_parse_ex(smi, SMILES_PARSE_SYNTAX_ONLY);
        alloc_count = 0;
        counting = true;
        if (!g) {
            counting = false;
            failures++;
            printf("  [FAIL] %s: parse failed\n", smi);
            break;
        }
        bool ok = smiles_detect_rings(g);
        counting = false;
        if (ok && alloc_count < fail_at) { smiles_graph_free(g); break; }   /* no failure hit */
        if (!ok && alloc_count < fail_at) {
            failures++;
            printf("  [FAIL] %s: detect failed without an injected failure\n", smi);
            smiles_graph_free(g);
            break;
        }
        tried++;
        if (ok || g->ring_count != 0 || g->ring_info != NULL || g->ring_atoms != NULL) {
            failures++;
            printf("  [FAIL] %s: allocation %ld failed but state not clean\n", smi, fail_at);
        }
        smiles_graph_free(g);
    }
    printf("  [OK] %s: %d failure points exercised\n", smi, tried);
}

int main(void) {
    printf("=== Ring perception: allocation failures ===\n");
    run("c1ccc2ccccc2c1");
    run("C1C2CC3CC1CC(C2)C3");
    run("C1Cc2ccc(cc2)CCc2ccc1cc2");
    run("C1CCC2(C1)CCCCC2.CCO");
    return failures == 0 ? 0 : 1;
}
