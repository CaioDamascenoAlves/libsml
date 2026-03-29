/**
 * Feature Extractor for Tox21 GNN Training
 *
 * Uses libsml to parse SMILES and extract rich atom features.
 * Outputs a binary file readable by numpy.
 *
 * Per-atom features (8 values):
 *   [0] atom_type (0-31, capped)
 *   [1] degree (from CSR, 0-6)
 *   [2] formal_charge (-2 to +2, clipped)
 *   [3] is_aromatic (0 or 1)
 *   [4] hybridization (0=SP3, 1=SP2, 2=SP, 3=AROMATIC, 4=UNKNOWN)
 *   [5] hydrogen_count (0-4, capped)
 *   [6] is_in_ring (0 or 1)
 *   [7] num_bonds_double_or_triple (0-3)
 *
 * Output format (binary):
 *   Header: num_molecules (uint32), feat_dim (uint32)
 *   Per molecule:
 *     num_atoms (uint16), label (int8), padding (uint8)
 *     atom_features (num_atoms * feat_dim * float32)
 *     adjacency CSR: row_ptr (num_atoms+1 * uint32), col_idx (num_edges * uint32)
 *
 * Usage: ./extract_features <tox21.csv> <output.bin> [endpoint]
 */

#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FEAT_DIM 12
#define MAX_LINE 8192
#define MAX_ATOMS 256

/* Find column index by name in CSV header */
static int find_column(const char* header, const char* name) {
    char buf[MAX_LINE];
    strncpy(buf, header, MAX_LINE - 1);
    buf[MAX_LINE - 1] = '\0';
    int col = 0;
    char* tok = strtok(buf, ",\n\r");
    while (tok) {
        if (strcmp(tok, name) == 0) return col;
        col++;
        tok = strtok(NULL, ",\n\r");
    }
    return -1;
}

/* Get the Nth comma-separated field from a line */
static const char* get_field(const char* line, int n, char* out, int out_size) {
    int col = 0;
    const char* p = line;
    while (col < n && *p) {
        if (*p == ',') col++;
        p++;
    }
    if (col != n) return NULL;
    int i = 0;
    while (*p && *p != ',' && *p != '\n' && *p != '\r' && i < out_size - 1) {
        out[i++] = *p++;
    }
    out[i] = '\0';
    return out;
}

/* Check if atom is in any ring */
static int atom_in_ring(const SmilesGraph* g, int atom_idx) {
    for (int r = 0; r < g->ring_count; r++) {
        for (int j = 0; j < g->ring_sizes[r]; j++) {
            if (g->ring_atoms[r][j] == atom_idx) return 1;
        }
    }
    return 0;
}

/* Count double/triple bonds for an atom */
static int count_multi_bonds(const SmilesGraph* g, int atom_idx) {
    int count = 0;
    int start = g->row_ptr[atom_idx];
    int end = g->row_ptr[atom_idx + 1];
    for (int e = start; e < end; e++) {
        if (g->bond_types[e] == SMILES_BOND_DOUBLE ||
            g->bond_types[e] == SMILES_BOND_TRIPLE) {
            count++;
        }
    }
    return count;
}

/* Smallest ring containing this atom (0 if not in ring) */
static int smallest_ring_size(const SmilesGraph* g, int atom_idx) {
    int smallest = 999;
    for (int r = 0; r < g->ring_count; r++) {
        for (int j = 0; j < g->ring_sizes[r]; j++) {
            if (g->ring_atoms[r][j] == atom_idx) {
                if (g->ring_sizes[r] < smallest) smallest = g->ring_sizes[r];
                break;
            }
        }
    }
    return (smallest == 999) ? 0 : smallest;
}

/* Count aromatic neighbors */
static int count_aromatic_neighbors(const SmilesGraph* g, int atom_idx) {
    int count = 0;
    int start = g->row_ptr[atom_idx];
    int end = g->row_ptr[atom_idx + 1];
    for (int e = start; e < end; e++) {
        int neighbor = g->col_indices[e];
        if (g->atoms[neighbor].is_aromatic == SMILES_AROMATIC_TRUE) count++;
    }
    return count;
}

/* Count bond types for an atom: single, double, triple, aromatic */
static void count_bond_types(const SmilesGraph* g, int atom_idx,
                              int* n_single, int* n_double, int* n_triple, int* n_arom) {
    *n_single = *n_double = *n_triple = *n_arom = 0;
    int start = g->row_ptr[atom_idx];
    int end = g->row_ptr[atom_idx + 1];
    for (int e = start; e < end; e++) {
        switch (g->bond_types[e]) {
            case SMILES_BOND_SINGLE: (*n_single)++; break;
            case SMILES_BOND_DOUBLE: (*n_double)++; break;
            case SMILES_BOND_TRIPLE: (*n_triple)++; break;
            case SMILES_BOND_AROMATIC: (*n_arom)++; break;
            default: break;
        }
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <tox21.csv> <output.bin> [endpoint]\n", argv[0]);
        fprintf(stderr, "Default endpoint: NR-AhR\n");
        return 1;
    }

    const char* csv_path = argv[1];
    const char* out_path = argv[2];
    const char* endpoint = (argc > 3) ? argv[3] : "NR-AhR";

    FILE* csv = fopen(csv_path, "r");
    if (!csv) { fprintf(stderr, "Cannot open %s\n", csv_path); return 1; }

    /* Parse header */
    char header[MAX_LINE];
    if (!fgets(header, MAX_LINE, csv)) { fclose(csv); return 1; }

    int label_col = find_column(header, endpoint);
    int smiles_col = find_column(header, "smiles");
    if (label_col < 0 || smiles_col < 0) {
        fprintf(stderr, "Cannot find columns: endpoint=%s(%d) smiles(%d)\n",
                endpoint, label_col, smiles_col);
        fclose(csv);
        return 1;
    }
    printf("Columns: %s=%d, smiles=%d\n", endpoint, label_col, smiles_col);

    /* First pass: count valid molecules */
    FILE* out = fopen(out_path, "wb");
    if (!out) { fprintf(stderr, "Cannot create %s\n", out_path); fclose(csv); return 1; }

    /* Write placeholder header */
    uint32_t num_mols = 0;
    uint32_t feat_dim = FEAT_DIM;
    fwrite(&num_mols, sizeof(uint32_t), 1, out);
    fwrite(&feat_dim, sizeof(uint32_t), 1, out);

    char line[MAX_LINE], field[MAX_LINE];
    int total = 0, parsed = 0, skipped = 0;

    while (fgets(line, MAX_LINE, csv)) {
        total++;

        /* Get label */
        if (!get_field(line, label_col, field, sizeof(field))) continue;
        if (field[0] != '0' && field[0] != '1') { skipped++; continue; }
        int8_t label = field[0] - '0';

        /* Get SMILES */
        if (!get_field(line, smiles_col, field, sizeof(field))) continue;
        if (strlen(field) == 0) continue;

        /* Parse with libsml */
        SmilesGraph* g = smiles_parse(field);
        if (!g || g->num_atoms == 0 || g->num_atoms > MAX_ATOMS) {
            if (g) smiles_graph_free(g);
            skipped++;
            continue;
        }

        /* Detect rings and aromaticity */
        smiles_detect_rings(g);
        smiles_detect_aromaticity(g);

        int n = g->num_atoms;

        /* Write molecule: num_atoms (u16) + label (i8) + padding (u8) */
        uint16_t na = (uint16_t)n;
        uint8_t pad = 0;
        fwrite(&na, sizeof(uint16_t), 1, out);
        fwrite(&label, sizeof(int8_t), 1, out);
        fwrite(&pad, sizeof(uint8_t), 1, out);

        /* Extract and write atom features */
        for (int i = 0; i < n; i++) {
            float feat[FEAT_DIM];
            SmilesAtom* a = &g->atoms[i];

            /* [0] atom type (capped at 31) */
            feat[0] = (float)(a->type < 32 ? a->type : 31);

            /* [1] degree from CSR */
            int degree = g->row_ptr[i + 1] - g->row_ptr[i];
            feat[1] = (float)(degree < 6 ? degree : 6);

            /* [2] formal charge (clipped) */
            int chg = a->charge;
            if (chg < -2) chg = -2;
            if (chg > 2) chg = 2;
            feat[2] = (float)chg;

            /* [3] is aromatic */
            feat[3] = (a->is_aromatic == SMILES_AROMATIC_TRUE) ? 1.0f : 0.0f;

            /* [4] hybridization */
            SmilesHybridization hyb = smiles_atom_hybridization(g, i);
            feat[4] = (float)hyb;  /* 0=SP3, 1=SP2, 2=SP, 3=AROMATIC, 4=UNKNOWN */

            /* [5] hydrogen count (capped at 4) */
            int hs = a->hydrogen_count;
            feat[5] = (float)(hs < 4 ? hs : 4);

            /* [6] is in ring */
            feat[6] = (float)atom_in_ring(g, i);

            /* [7] multi-bond count */
            int mb = count_multi_bonds(g, i);
            feat[7] = (float)(mb < 3 ? mb : 3);

            /* [8] smallest ring size (0 if not in ring, capped at 8) */
            int srs = smallest_ring_size(g, i);
            feat[8] = (float)(srs < 8 ? srs : 8);

            /* [9] num aromatic neighbors */
            int an = count_aromatic_neighbors(g, i);
            feat[9] = (float)(an < 4 ? an : 4);

            /* [10] num single bonds, [11] num aromatic bonds */
            int ns, nd, nt, na;
            count_bond_types(g, i, &ns, &nd, &nt, &na);
            feat[10] = (float)(ns < 4 ? ns : 4);
            feat[11] = (float)(na < 4 ? na : 4);

            fwrite(feat, sizeof(float), FEAT_DIM, out);
        }

        /* Write CSR: row_ptr (n+1 uint32) + col_idx (num_edges uint32) */
        int num_edges = g->row_ptr[n];
        uint32_t ne32 = (uint32_t)num_edges;
        fwrite(&ne32, sizeof(uint32_t), 1, out);
        for (int i = 0; i <= n; i++) {
            uint32_t rp = (uint32_t)g->row_ptr[i];
            fwrite(&rp, sizeof(uint32_t), 1, out);
        }
        for (int i = 0; i < num_edges; i++) {
            uint32_t ci = (uint32_t)g->col_indices[i];
            fwrite(&ci, sizeof(uint32_t), 1, out);
        }

        smiles_graph_free(g);
        parsed++;
        num_mols++;

        if (parsed % 1000 == 0) {
            printf("\r  Processed: %d/%d (skipped: %d)", parsed, total, skipped);
            fflush(stdout);
        }
    }

    /* Rewrite header with actual count */
    fseek(out, 0, SEEK_SET);
    fwrite(&num_mols, sizeof(uint32_t), 1, out);

    fclose(csv);
    fclose(out);

    printf("\n\nDone!\n");
    printf("  Total lines:  %d\n", total);
    printf("  Parsed:       %d\n", parsed);
    printf("  Skipped:      %d\n", skipped);
    printf("  Features/atom: %d\n", FEAT_DIM);
    printf("  Output:       %s\n", out_path);

    return 0;
}
