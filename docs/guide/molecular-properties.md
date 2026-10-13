# Molecular Properties Guide

How to compute simple physicochemical descriptors with libsml.

## Overview

The descriptors live in the opt-in header `smiles_properties.h`; stereochemistry
(CIP labels) lives in the core header `smiles.h`. Include them like this, in exactly
one translation unit:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
```

Available functions:

| Function | Header | Returns |
|----------|--------|---------|
| `smiles_atom_hybridization(graph, i)` | `smiles_properties.h` | `SmilesHybridization` (sp3/sp2/sp/aromatic/unknown) |
| `smiles_atom_total_hydrogens(graph, i)` | `smiles_properties.h` | explicit + implicit H on atom `i` |
| `smiles_calculate_logp(graph)` | `smiles_properties.h` | `float`, element-count LogP model |
| `smiles_calculate_tpsa(graph)` | `smiles_properties.h` | `float`, simplified Ertl TPSA (Å²) |
| `smiles_calculate_molecular_weight(graph)` | `smiles_properties.h` | `float`, Da |
| `smiles_count_hbd(graph)` / `smiles_count_hba(graph)` | `smiles_properties.h` | `int` |
| `smiles_lipinski_rule_of_five(graph)` | `smiles_properties.h` | `LipinskiResult` |
| `smiles_assign_cip_chirality(graph)` / `smiles_get_cip_chirality(graph, i)` | `smiles.h` | `bool` / `SmilesCIPChirality` |

::: warning Simplified models
These descriptors are lightweight approximations intended for fast screening, not
reference implementations. Read the [Known Limitations](#known-limitations) section
before relying on any value.
:::

---

## 1. Atomic Hybridization

The hybridization is derived from the number of π bonds at the atom: 0 π bonds is
sp3, 1 is sp2, 2 is sp. Atoms flagged aromatic (`is_aromatic == SMILES_AROMATIC_TRUE`)
return `SMILES_AROMATIC`. Lowercase atoms in the SMILES are flagged aromatic by the
parser itself, so no ring perception is needed for them. Lone pairs and conjugation
are not considered (an amide nitrogen, for instance, is reported as sp3).

### Example

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>

int main(void) {
    SmilesGraph* graph = smiles_parse("CC=CC#N"); /* Mixed hybridization */
    if (!graph) return 1;

    /* Indexed by SmilesHybridization: SMILES_SP3, SMILES_SP2, SMILES_SP,
       SMILES_AROMATIC, SMILES_UNKNOWN */
    const char* hyb_names[] = {"sp3", "sp2", "sp", "aromatic", "unknown"};

    for (int i = 0; i < graph->num_atoms; i++) {
        SmilesHybridization hyb = smiles_atom_hybridization(graph, i);
        printf("Atom %d: %s\n", i, hyb_names[hyb]);
    }

    /* Output:
     * Atom 0: sp3
     * Atom 1: sp2
     * Atom 2: sp2
     * Atom 3: sp
     * Atom 4: sp
     */

    smiles_graph_free(graph);
    return 0;
}
```

### API Reference

```c
SmilesHybridization smiles_atom_hybridization(const SmilesGraph* graph, int atom_index);

/* Return values (enum SmilesHybridization, declared in smiles.h):
 * SMILES_SP3      - no pi bonds
 * SMILES_SP2      - one pi bond
 * SMILES_SP       - two pi bonds
 * SMILES_AROMATIC - atom flagged aromatic
 * SMILES_UNKNOWN  - invalid input or more than two pi bonds
 */
```

Complexity: O(degree) per atom.

---

## 2. Stereochemistry Labels (R/S)

`smiles_assign_cip_chirality()` (core header `smiles.h`) fills
`atoms[i].cip_chirality` for every atom that carries a tetrahedral marker and has
exactly four substituents (implicit hydrogens included). It also sets
`SMILES_BOND_STEREO_CIS` / `SMILES_BOND_STEREO_TRANS` on double bonds whose two
sides carry `/` or `\` markers.

```c
SmilesGraph* graph = smiles_parse("C[C@@H](O)CC");
if (graph && smiles_assign_cip_chirality(graph)) {
    for (int i = 0; i < graph->num_atoms; i++) {
        SmilesCIPChirality label = smiles_get_cip_chirality(graph, i);
        if (label == SMILES_CIP_R) printf("Atom %d: R\n", i);
        else if (label == SMILES_CIP_S) printf("Atom %d: S\n", i);
    }
}
smiles_graph_free(graph);
```

::: danger Not a CIP implementation
The current implementation maps the SMILES marker directly to a label
(`@` gives `SMILES_CIP_R`, `@@` gives `SMILES_CIP_S`) without ranking the
substituents. A real CIP descriptor depends on the substituent priorities and on
the neighbour order in the SMILES string, so the returned label is wrong in
general. For example, `C[C@H](O)CC` is (S)-butan-2-ol, but the function reports R.
Do not use these labels for stereochemical assignment.
:::

The parsed tetrahedral marker itself is reliable and is available in
`atoms[i].stereochemistry` (`SMILES_STEREO_TETRA_CW` for `@`,
`SMILES_STEREO_TETRA_CCW` for `@@`; note that OpenSMILES defines `@` as
anticlockwise, so the enum names do not follow the specification's convention).

---

## 3. LogP (Lipophilicity)

`smiles_calculate_logp()` is a linear model on element counts, fitted on a
26-molecule set (r² = 0.80 on that set, per the header):

```
LogP = 0.4415·nC − 0.7146·nO − 0.5941·nN + 0.30·nS + 0.30·nP − 0.0039
```

It is **not** the Wildman–Crippen atom-type method (which uses dozens of
environment-specific atom types). Halogens currently contribute nothing (they are
not counted), and hydrogens have a zero coefficient.

### Example

```c
SmilesGraph* graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* Aspirin */

float logp = smiles_calculate_logp(graph);
printf("LogP: %.2f\n", logp); /* Output: LogP: 1.11 (experimental: 1.19) */

smiles_graph_free(graph);
```

### Interpretation

| LogP Range | Typical behaviour |
|------------|-------------------|
| < 0 | Hydrophilic, poor passive membrane permeability |
| 0 to 3 | Balanced; common range for oral drugs |
| 3 to 5 | Lipophilic |
| > 5 | Very lipophilic, poor aqueous solubility (Lipinski violation) |

### Batch Processing

```c
const char* drugs[] = {
    "CC(=O)Oc1ccccc1C(=O)O",       /* Aspirin */
    "CC(C)Cc1ccc(cc1)C(C)C(=O)O",  /* Ibuprofen */
    "CC(=O)Nc1ccc(O)cc1"           /* Paracetamol */
};

for (int i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse(drugs[i]);
    if (g) {
        printf("%s: LogP = %.2f\n", drugs[i], smiles_calculate_logp(g));
        smiles_graph_free(g);
    }
}
/* Output: 1.11, 4.31, 1.51 */
```

### Validation

- On the 26-molecule fitting set: r² = 0.80 (RMSE 0.59), as documented in
  `include/smiles_properties.h`.
- On 7,092 ChEMBL molecules compared with RDKit's Crippen LogP: r² = 0.56,
  MAE = 2.20 (`benchmarks/results/plots/statistics_summary.json`). Treat the value
  as a coarse estimate.

Complexity: O(V).

---

## 4. TPSA (Topological Polar Surface Area)

A simplified version of the fragment contributions of Ertl et al. (2000). Only O, N
and S atoms contribute; the fragment is chosen from the atom's degree, its double
and triple bonds and its implicit hydrogens (no SMARTS matching). Implicit
hydrogens are inferred from the degree, so aromatic bonds count as single bonds:

| Fragment | Contribution (Å²) |
|----------|------------------|
| O with H (-OH, also the OH of -COOH) | 20.23 |
| O double-bonded (C=O) or terminal | 17.07 |
| O with two neighbours (ether, ester) | 9.23 |
| N with ≥ 2 H (-NH2) | 26.02 |
| N with 1 H, no double bond (-NH-) | 12.03 |
| N double-bonded, aromatic with three neighbours, or other | 12.89 |
| non-aromatic N with three neighbours, no H, no double bond | 3.24 |
| S double-bonded (=S) | 32.09 |
| other S | 25.30 |

### Example

```c
SmilesGraph* graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* Aspirin */

float tpsa = smiles_calculate_tpsa(graph);
printf("TPSA: %.2f A^2\n", tpsa); /* Output: TPSA: 63.60 A^2 */

smiles_graph_free(graph);
```

### Pharmacological Thresholds

| TPSA (Å²) | Common interpretation |
|-----------|-----------------------|
| < 90 | Blood–brain barrier penetration plausible (CNS drugs usually < 60–70) |
| < 140 | Good oral absorption expected |
| > 140 | Poor passive absorption |

### Ester vs Carboxylic Acid

```c
/* Ethyl acetate: C=O (17.07) + ester O (9.23) */
SmilesGraph* ester = smiles_parse("CC(=O)OCC");
printf("Ester TPSA: %.2f\n", smiles_calculate_tpsa(ester)); /* 26.30 */

/* Acetic acid: C=O (17.07) + OH (20.23) */
SmilesGraph* acid = smiles_parse("CC(=O)O");
printf("Acid TPSA: %.2f\n", smiles_calculate_tpsa(acid));   /* 37.30 */

smiles_graph_free(ester);
smiles_graph_free(acid);
```

### Validation

- On 7,092 ChEMBL molecules compared with RDKit TPSA: r² = 0.9455, MAE = 12.31 Å²
  (`benchmarks/results/plots/statistics_summary.json`).
- Reference: Ertl, Rohde & Selzer (2000) *J. Med. Chem.* 43:3714-3717.

Complexity: O(V + Σ deg²), i.e. linear for bounded-degree molecular graphs.

---

## 5. Molecular Weight, H-Bond Donors and Acceptors

- `smiles_calculate_molecular_weight()` sums the atomic weights of C, N, O, S and P
  plus implicit hydrogens.
- `smiles_count_hbd()` counts the hydrogens on O, N and S (so `-NH2` counts 2).
- `smiles_count_hba()` counts every N and O atom.

All three are O(V + E).

---

## 6. Lipinski Rule of Five

`smiles_lipinski_rule_of_five()` evaluates the four Lipinski criteria; a molecule
passes with at most one violation.

### Example

```c
SmilesGraph* graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* Aspirin */

LipinskiResult result = smiles_lipinski_rule_of_five(graph);

printf("Drug-likeness: %s\n", result.passes ? "PASS" : "FAIL");
printf("Violations: %d/4\n", result.violations);
printf("MW: %.2f Da (limit: 500)\n", result.mw);
printf("LogP: %.2f (limit: 5)\n", result.logp);
printf("HBD: %d (limit: 5)\n", result.hbd);
printf("HBA: %d (limit: 10)\n", result.hba);
printf("Message: %s\n", result.violation_msg);

/* Output:
 * Drug-likeness: PASS
 * Violations: 0/4
 * MW: 186.21 Da (limit: 500)   <- true value is 180.16, see Known Limitations
 * LogP: 1.11 (limit: 5)
 * HBD: 1 (limit: 5)
 * HBA: 4 (limit: 10)
 * Message: All rules passed
 */

smiles_graph_free(graph);
```

### Result Structure

```c
typedef struct {
    bool passes;             /* true if at most 1 rule is violated */
    int violations;          /* 0-4 */
    float mw;                /* molecular weight (Da) */
    float logp;
    int hbd;                 /* H-bond donors */
    int hba;                 /* H-bond acceptors */
    char violation_msg[512]; /* "All rules passed" or "N violation(s): MW>500; ..." */
} LipinskiResult;
```

### Lipinski Rules

| Rule | Threshold |
|------|-----------|
| Molecular Weight | ≤ 500 Da |
| LogP | ≤ 5 |
| H-Bond Donors (HBD) | ≤ 5 |
| H-Bond Acceptors (HBA) | ≤ 10 |

**Passing criterion**: at most 1 violation (Lipinski et al., 1997/2001).

### Batch Screening

```c
void screen_library(const char** smiles_array, int count) {
    int passed = 0;

    for (int i = 0; i < count; i++) {
        SmilesGraph* g = smiles_parse(smiles_array[i]);
        if (!g) continue;

        LipinskiResult result = smiles_lipinski_rule_of_five(g);

        if (result.passes) {
            passed++;
            printf("[PASS] %s\n", smiles_array[i]);
        } else {
            printf("[FAIL] %s (%s)\n", smiles_array[i], result.violation_msg);
        }

        smiles_graph_free(g);
    }

    if (count > 0) {
        printf("\nScreening Summary: %d/%d passed (%.1f%%)\n",
               passed, count, 100.0 * passed / count);
    }
}
```

---

## Complete Example: Drug Analysis

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
#include <stdio.h>

static void analyze_drug(const char* name, const char* smiles) {
    printf("=== %s ===\n", name);
    printf("SMILES: %s\n", smiles);

    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) {
        printf("ERROR: Failed to parse\n\n");
        return;
    }

    float mw = smiles_calculate_molecular_weight(graph);
    float logp = smiles_calculate_logp(graph);
    float tpsa = smiles_calculate_tpsa(graph);
    int hbd = smiles_count_hbd(graph);
    int hba = smiles_count_hba(graph);
    LipinskiResult lipinski = smiles_lipinski_rule_of_five(graph);

    printf("Molecular Weight: %.2f Da\n", mw);
    printf("LogP: %.2f\n", logp);
    printf("TPSA: %.2f A^2\n", tpsa);
    printf("H-Bond Donors: %d\n", hbd);
    printf("H-Bond Acceptors: %d\n", hba);
    printf("Lipinski: %s (%d violations)\n",
           lipinski.passes ? "PASS" : "FAIL", lipinski.violations);

    printf("TPSA < 90: %s\n", tpsa < 90.0f ? "yes" : "no");
    printf("TPSA < 140: %s\n\n", tpsa < 140.0f ? "yes" : "no");

    smiles_graph_free(graph);
}

int main(void) {
    analyze_drug("Aspirin", "CC(=O)Oc1ccccc1C(=O)O");
    analyze_drug("Caffeine", "CN1C=NC2=C1C(=O)N(C(=O)N2C)C");
    analyze_drug("Ibuprofen", "CC(C)Cc1ccc(cc1)C(C)C(=O)O");
    return 0;
}
```

Compile with `gcc -std=c99 -O2 -Iinclude drug.c -o drug -lm`.

---

## Known Limitations

Observed with the current headers (October 2026):

- **Molecular weight** counts only C, N, O, S and P; halogens and other elements are
  ignored (DDT, `ClC(Cl)(Cl)C(c1ccc(Cl)cc1)c1ccc(Cl)cc1`, gives 189.32 instead of
  354.49). Implicit hydrogens are inferred from the degree, so aromatic carbons get
  one hydrogen too many: aspirin gives 186.21 instead of 180.16, benzene 84.16
  instead of 78.11. `smiles_atom_total_hydrogens()` handles aromatic atoms correctly.
- **LogP** ignores halogens and is an element-count model (see section 3).
- **TPSA** is fragment-approximate. Aromatic nitrogens with two ring neighbours
  are treated as `-NH-` (12.03 Å²; pyridine gives 12.03 instead of Ertl's 12.89,
  pyrrole 12.03 instead of 15.79), N-substituted aromatic nitrogens get 12.89
  instead of 4.41, and N-oxides, charged atoms and phosphorus are not handled.
- **HBA** counts every N and O, including amide and pyrrole-type nitrogens.
- **R/S labels** are not CIP descriptors (see section 2).

---

## Performance

| Property | Complexity |
|----------|------------|
| Hybridization | O(degree) per atom |
| CIP labels (`smiles_assign_cip_chirality`) | O(V + E·d) |
| LogP | O(V) |
| TPSA | O(V + Σ deg²) |
| Molecular weight, HBD | O(V + E) |
| HBA | O(V) |
| Lipinski (MW + LogP + HBD + HBA) | O(V + E) |

Measured throughput (`benchmarks/CANONICAL_RESULTS.md`, section 9): LogP + TPSA +
MW over pre-parsed ChEMBL graphs runs at **1.434 M mol/s on 1 thread** and
**3.645 M mol/s on 12 threads** (AMD Ryzen 5 5500U). Parsing cost is not included;
see the [benchmarks page](/benchmarks/performance) for parse throughput.

---

## References

1. **Wildman & Crippen** (1999): LogP prediction by atomic contributions. *J. Chem. Inf. Comput. Sci.* 39:868-873 (reference method; libsml uses a simpler model)
2. **Ertl, Rohde & Selzer** (2000): Fast TPSA calculation. *J. Med. Chem.* 43:3714-3717
3. **Lipinski et al.** (1997; reprinted 2001): Rule of Five. *Adv. Drug Deliv. Rev.* 23:3-25; 46:3-26
4. **Cahn, Ingold & Prelog** (1966): CIP nomenclature. *Angew. Chem. Int. Ed.* 5:385-415
5. **Gillespie & Nyholm** (1957): VSEPR theory. *Q. Rev. Chem. Soc.* 11:339-380

---

## Next Steps

- [Graph Algorithms Guide](/guide/graph-algorithms) - Molecular topology analysis
- [API Reference](/api/properties) - Function documentation
- [Benchmarks](/benchmarks/performance) - Parse throughput and comparison with RDKit
