# Molecular Properties API

Physicochemical descriptors for drug-discovery filtering, provided by the
opt-in module `smiles_properties.h`.

## Overview

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"
```

The module provides:

- **LogP** - Lipophilicity, linear atom-count model with Wildman-Crippen-style coefficients
- **TPSA** - Topological Polar Surface Area, simplified Ertl fragment contributions
- **Molecular Weight** - Average molecular weight including implicit hydrogens
- **H-Bond Donors/Acceptors** - Hydrogen bonding capacity
- **Lipinski Rule of Five** - Drug-likeness filter
- **Hybridization and hydrogen count** - Per-atom helpers

All functions are read-only on the graph and work on the output of
`smiles_parse()`; they do not require ring perception unless stated.

::: warning Simplified models
These descriptors are approximations, not reimplementations of the reference
methods. Known limitations of the current implementation:
- `smiles_calculate_logp()` counts only C, N, O, S and P atoms (halogens and
  other elements contribute nothing); it does not use Wildman-Crippen atom typing.
- `smiles_calculate_molecular_weight()` adds masses only for C, N, O, S and P
  (halogens and other elements contribute 0 Da), and over-counts implicit
  hydrogens on aromatic (lowercase) carbons: benzene `c1ccccc1` yields 84.16
  instead of 78.11.
- `smiles_calculate_tpsa()` uses neighbourhood rules instead of the full Ertl
  SMARTS fragment table.
:::

---

## Lipophilicity

### smiles_calculate_logp()

```c
float smiles_calculate_logp(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Parsed molecular graph

**Returns:**
- Estimated LogP (octanol/water partition coefficient)
- `0.0` if `graph` is `NULL` or empty

**Method:** `LogP = sum(coefficient[element] x count[element]) + intercept`,
with per-element coefficients for C, N, O, S and P fitted by linear regression
(inspired by Wildman and Crippen, 1999).

**Example:**
```c
SmilesGraph* aspirin = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");
float logp = smiles_calculate_logp(aspirin);
printf("Aspirin LogP: %.2f\n", logp);  /* Output: 1.11 */
smiles_graph_free(aspirin);
```

**Reference:** Wildman, S. A.; Crippen, G. M. *J. Chem. Inf. Comput. Sci.* **1999**, *39*, 868-873

---

## Polar Surface Area

### smiles_calculate_tpsa()

```c
float smiles_calculate_tpsa(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Parsed molecular graph

**Returns:**
- TPSA in Å² (square angstroms)
- `0.0` if `graph` is `NULL` or empty

Contributions are assigned to O, N and S atoms from their neighbourhood
(hydroxyl, carbonyl, ether, amine, imine, thioether, and so on). Carboxylic acids
and esters are distinguished: `CC(=O)O` gives 37.30 Å², `CC(=O)OC` gives 26.30 Å².

**Typical thresholds:**
- Good oral bioavailability: TPSA < 140 Å²
- Blood-brain barrier permeability: TPSA < 90 Å²

**Example:**
```c
SmilesGraph* caffeine = smiles_parse("CN1C=NC2=C1C(=O)N(C(=O)N2C)C");
float tpsa = smiles_calculate_tpsa(caffeine);
printf("Caffeine TPSA: %.2f\n", tpsa);  /* Output: 56.75 */
smiles_graph_free(caffeine);
```

**Reference:** Ertl, P.; Rohde, B.; Selzer, P. *J. Med. Chem.* **2000**, *43*, 3714-3717

---

## Molecular Weight

### smiles_calculate_molecular_weight()

```c
float smiles_calculate_molecular_weight(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Parsed molecular graph

**Returns:**
- Average molecular weight in Daltons (g/mol), including implicit hydrogens
- `0.0` if `graph` is `NULL` or empty

Standard atomic weights: C 12.011, H 1.008, N 14.007, O 15.999, S 32.06,
P 30.974 (see the limitations above).

**Example:**
```c
SmilesGraph* ethanol = smiles_parse("CCO");
float mw = smiles_calculate_molecular_weight(ethanol);
printf("Ethanol MW: %.2f Da\n", mw);  /* Output: 46.07 Da */
smiles_graph_free(ethanol);
```

---

## Hydrogen Bonding

### smiles_count_hbd()

Count hydrogen bond donors.

```c
int smiles_count_hbd(const SmilesGraph* graph);
```

**Returns:**
- Total number of hydrogens on O, N and S atoms (each O-H, N-H or S-H counts once)
- `0` if `graph` is `NULL` or empty

**Example:**
```c
SmilesGraph* glycerol = smiles_parse("OCC(O)CO");
int hbd = smiles_count_hbd(glycerol);
printf("Glycerol HBD: %d\n", hbd);  /* Output: 3 */
smiles_graph_free(glycerol);
```

---

### smiles_count_hba()

Count hydrogen bond acceptors.

```c
int smiles_count_hba(const SmilesGraph* graph);
```

**Returns:**
- Number of N and O atoms
- `0` if `graph` is `NULL` or empty

**Example:**
```c
SmilesGraph* morphine = smiles_parse("CN1CCC23C4C1CC5=C2C(=C(C=C5)O)OC3C(C=C4)O");
int hba = smiles_count_hba(morphine);
printf("Morphine HBA: %d\n", hba);  /* Output: 4 */
smiles_graph_free(morphine);
```

---

## Drug-Likeness

### smiles_lipinski_rule_of_five()

Evaluate Lipinski's Rule of Five.

```c
typedef struct {
    bool passes;             /* true if at most 1 rule is violated */
    int violations;          /* number of rules violated (0-4) */
    float mw;                /* molecular weight (Da) */
    float logp;              /* LogP */
    int hbd;                 /* H-bond donors */
    int hba;                 /* H-bond acceptors */
    char violation_msg[512]; /* human-readable summary */
} LipinskiResult;

LipinskiResult smiles_lipinski_rule_of_five(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Parsed molecular graph

**Returns:**
- `LipinskiResult` by value. For a `NULL` or empty graph, `passes` is `false`
  and `violation_msg` is `"Invalid molecule"`.

**Lipinski Criteria:**
1. Molecular Weight ≤ 500 Da
2. LogP ≤ 5
3. H-Bond Donors ≤ 5
4. H-Bond Acceptors ≤ 10

A molecule passes when it violates at most one criterion.

**Example:**
```c
SmilesGraph* ibuprofen = smiles_parse("CC(C)Cc1ccc(cc1)C(C)C(=O)O");
LipinskiResult ro5 = smiles_lipinski_rule_of_five(ibuprofen);

printf("Ibuprofen: %s (%s)\n", ro5.passes ? "passes Ro5" : "fails Ro5",
       ro5.violation_msg);
/* Output: Ibuprofen: passes Ro5 (All rules passed) */

smiles_graph_free(ibuprofen);
```

**Reference:**
Lipinski, C. A.; Lombardo, F.; Dominy, B. W.; Feeney, P. J. *Adv. Drug Deliv. Rev.* **2001**, *46*, 3-26

---

## Atom-Level Helpers

### smiles_atom_hybridization()

```c
SmilesHybridization smiles_atom_hybridization(const SmilesGraph* graph, int atom_index);
```

**Returns:** `SMILES_SP3`, `SMILES_SP2`, `SMILES_SP`, `SMILES_AROMATIC` or
`SMILES_UNKNOWN` (invalid index). Determined from the number of pi bonds
(double = 1, triple = 2); atoms flagged aromatic return `SMILES_AROMATIC`.

### smiles_atom_total_hydrogens()

```c
int smiles_atom_total_hydrogens(const SmilesGraph* graph, int atom_index);
```

**Returns:** explicit plus implicit hydrogens on the atom (`CCO`: 3, 2, 1), or
`0` on invalid input.

---

## Complete Example

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"

int main(void) {
    const char* smiles = "CC(=O)Oc1ccccc1C(=O)O";  /* Aspirin */
    SmilesGraph* graph = smiles_parse(smiles);
    LipinskiResult ro5;

    if (!graph) {
        fprintf(stderr, "Parse error\n");
        return 1;
    }

    ro5 = smiles_lipinski_rule_of_five(graph);

    printf("Molecule: %s\n", smiles);
    printf("LogP:     %.2f\n", smiles_calculate_logp(graph));
    printf("TPSA:     %.2f\n", smiles_calculate_tpsa(graph));
    printf("MW:       %.2f Da\n", smiles_calculate_molecular_weight(graph));
    printf("HBD:      %d\n", smiles_count_hbd(graph));
    printf("HBA:      %d\n", smiles_count_hba(graph));
    printf("Lipinski: %s\n", ro5.passes ? "PASS" : "FAIL");

    smiles_graph_free(graph);
    return 0;
}
```

Compile with `gcc -std=c99 -Iinclude example.c -lm`.

**Output:**
```
Molecule: CC(=O)Oc1ccccc1C(=O)O
LogP:     1.11
TPSA:     63.60
MW:       186.21 Da
HBD:      1
HBA:      4
Lipinski: PASS
```

The molecular weight shows the aromatic-hydrogen limitation described above
(the true average molecular weight of aspirin is 180.16 Da).

---

## Batch Processing

Process a file with one SMILES per line and print CSV:

```c
#include <stdio.h>
#include <string.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"

static int process_smiles_file(const char* filename) {
    FILE* fp = fopen(filename, "r");
    char line[1024];

    if (!fp) {
        perror(filename);
        return 1;
    }

    printf("SMILES,LogP,TPSA,MW,HBD,HBA,Ro5\n");

    while (fgets(line, sizeof(line), fp)) {
        SmilesGraph* g;
        line[strcspn(line, "\r\n")] = '\0';

        g = smiles_parse(line);
        if (!g) continue;

        printf("%s,%.2f,%.2f,%.2f,%d,%d,%s\n",
               line,
               smiles_calculate_logp(g),
               smiles_calculate_tpsa(g),
               smiles_calculate_molecular_weight(g),
               smiles_count_hbd(g),
               smiles_count_hba(g),
               smiles_lipinski_rule_of_five(g).passes ? "PASS" : "FAIL");

        smiles_graph_free(g);
    }

    fclose(fp);
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <file.smi>\n", argv[0]);
        return 1;
    }
    return process_smiles_file(argv[1]);
}
```

---

## Agreement with RDKit

Comparison against RDKit on 38 small molecules (drugs, aromatics, alkanes,
alcohols, acids, ketones, ethers, amines, halogenated compounds). Per-molecule
values are in `benchmarks/results/comparison_libsml_rdkit.csv`, statistics in
`benchmarks/results/statistics_summary.json`:

| Property | r² | RMSE | MAE |
|----------|------|------|-----|
| TPSA | 0.9985 | 0.82 Å² | 0.13 Å² |
| MW | 0.9253 | 18.39 Da | 6.50 Da |
| HBA | 0.9214 | 0.43 | 0.18 |
| HBD | 0.8987 | 0.28 | 0.08 |
| LogP | 0.7504 | 0.97 | 0.61 |

The MW error comes from the limitations listed in the overview (aromatic
hydrogens, halogens).

---

## Performance

Each descriptor is a single pass over the atoms and their CSR neighbours,
O(V + E), and allocates no memory.

Measured on an AMD Ryzen 5 5500U (`benchmarks/CANONICAL_RESULTS.md`, section 9):
LogP + TPSA + MW over pre-parsed graphs run at **1.434 M mol/s (1 thread)**
and **3.645 M mol/s (12 threads)**.

---

## See Also

- [API Reference](./reference) - Core parsing functions
- [Getting Started](../getting-started) - Quick start guide
- [Benchmarks](../benchmarks/performance) - Methodology and results
- [Examples](../examples/) - More code samples
