/**
 * Canonical parse-throughput benchmark (reproducible).
 *
 * Measures smiles_parse_ex() throughput at a given validation level and thread
 * count, so the whole {threads} x {flags} matrix is one committed tool. Reads a
 * dataset (bare SMILES per line, or CSV with SMILES as the last column) fully
 * into memory, then times parsing only (I/O excluded).
 *
 * Usage: ./benchmark_parse <dataset> [flags_hex] [threads]
 *   flags_hex: 0x00 syntax-only, 0x01 +valence, 0x03 +rings, 0x07 full
 *              (default 0x01 = smiles_parse default)
 *   threads:   OpenMP thread count (default 1)
 *
 * Build: make bench-parse   (uses -O3 -march=native -flto -fopenmp)
 */
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

static char* extract_smiles(char* line) {
    /* SMILES never contain commas; if present, take the last CSV field. */
    char* comma = strrchr(line, ',');
    return comma ? comma + 1 : line;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <dataset> [flags_hex] [threads]\n", argv[0]);
        return 1;
    }
    const char* path = argv[1];
    int flags = (argc > 2) ? (int)strtol(argv[2], NULL, 0) : SMILES_PARSE_VALIDATE_VALENCE;
    int threads = (argc > 3) ? atoi(argv[3]) : 1;
    omp_set_num_threads(threads);

    /* Load dataset fully into memory (excluded from timing). */
    FILE* f = fopen(path, "r");
    if (!f) { fprintf(stderr, "Cannot open %s\n", path); return 1; }
    size_t cap = 1 << 20, n = 0;
    char** smiles = (char**)malloc(cap * sizeof(char*));
    char line[8192];
    int header_skipped = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0] || line[0] == '#') continue;
        char* s = extract_smiles(line);
        /* Skip a CSV header row whose smiles field is literally "smiles". */
        if (!header_skipped && strcmp(s, "smiles") == 0) { header_skipped = 1; continue; }
        if (n == cap) { cap <<= 1; smiles = (char**)realloc(smiles, cap * sizeof(char*)); }
        smiles[n++] = strdup(s);
    }
    fclose(f);

    long ok = 0;
    double t0 = omp_get_wtime();
    #pragma omp parallel for schedule(static) reduction(+:ok)
    for (size_t i = 0; i < n; i++) {
        SmilesGraph* g = smiles_parse_ex(smiles[i], (SmilesParseFlags)flags);
        if (g) { ok++; smiles_graph_free(g); }
    }
    double dt = omp_get_wtime() - t0;

    fprintf(stderr,
        "dataset=%s flags=0x%02x threads=%d n=%zu ok=%ld (%.1f%%) time=%.3fs -> %.3f M mol/s\n",
        path, flags, threads, n, ok, 100.0 * ok / n, dt, (n / 1e6) / dt);
    return 0;
}
