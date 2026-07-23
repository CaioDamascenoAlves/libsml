/*
 * Test: smiles_parse() fast-path default (syntax-only)
 *
 * Regression guard for the parse-throughput regression: smiles_parse() must
 * default to the lightweight syntax-only path (no ring/aromaticity detection),
 * while smiles_parse_ex() remains available for explicit validation. Property
 * calculations (logp/tpsa) must stay correct under the fast default because
 * they depend only on atom types and implicit hydrogen counts.
 */
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>
#include <math.h>

static int failures = 0;

static void check(const char* name, int cond) {
    printf("%s %s\n", cond ? "OK  " : "FAIL", name);
    if (!cond) failures++;
}

int main(void) {
    /* Fast default: smiles_parse() must NOT auto-detect rings. */
    SmilesGraph* g = smiles_parse("C1CCCCC1"); /* cyclohexane */
    check("smiles_parse does not auto-detect rings (ring_count == 0)",
          g && g->ring_count == 0);
    smiles_graph_free(g);

    /* Explicit validation still works via smiles_parse_ex. */
    SmilesGraph* gr = smiles_parse_ex("C1CCCCC1", SMILES_PARSE_DETECT_RINGS);
    check("smiles_parse_ex(DETECT_RINGS) finds the ring (ring_count == 1)",
          gr && gr->ring_count == 1);
    smiles_graph_free(gr);

    /* Property calculations remain correct under the fast default. */
    SmilesGraph* b = smiles_parse("c1ccccc1"); /* benzene */
    float logp = smiles_calculate_logp(b);
    check("logp(benzene) correct under fast parse (~2.645)",
          fabsf(logp - 2.645f) < 0.05f);
    smiles_graph_free(b);

    SmilesGraph* a = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* aspirin */
    float tpsa = smiles_calculate_tpsa(a);
    check("tpsa(aspirin) correct under fast parse (~63.6)",
          fabsf(tpsa - 63.60f) < 0.5f);
    smiles_graph_free(a);

    printf("\n%s\n", failures == 0 ? "All fast-parse tests passed!" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
