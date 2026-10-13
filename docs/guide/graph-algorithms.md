# Graph Algorithms Guide

libsml exposes classical graph algorithms on the molecular graph (CSR) for
topology analysis. They live in the opt-in header `smiles_algorithms.h`; ring
perception and aromaticity are part of the core header `smiles.h`.

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"
```

Link with `-lm` (entropy functions use `logf`).

## Overview

| # | Topic | Functions | Header |
|---|-------|-----------|--------|
| 1 | PageRank | `smiles_molecular_pagerank`, `smiles_predict_reactive_site` | `smiles_algorithms.h` |
| 2 | Betweenness centrality | `smiles_betweenness_centrality`, `smiles_identify_linkers` | `smiles_algorithms.h` |
| 3 | Degree and closeness centrality | `smiles_degree_centrality`, `smiles_normalized_degree_centrality`, `smiles_closeness_centrality` | `smiles_algorithms.h` |
| 4 | Clustering | `smiles_local_clustering_coefficient`, `smiles_global_clustering_coefficient`, `smiles_transitivity` | `smiles_algorithms.h` |
| 5 | Community detection | `smiles_detect_communities`, `smiles_modularity` | `smiles_algorithms.h` |
| 6 | Shortest paths | `smiles_shortest_path_bfs`, `smiles_all_pairs_distances`, `smiles_eccentricity`, `smiles_molecular_diameter`, `smiles_molecular_radius` | `smiles_algorithms.h` |
| 7 | Shannon entropy | `smiles_molecular_entropy`, `smiles_classify_complexity` | `smiles_algorithms.h` |
| 8 | Graph and chirality entropy | `smiles_graph_entropy`, `smiles_count_chiral_centers`, `smiles_chirality_entropy`, `smiles_total_entropy` | `smiles_algorithms.h` |
| 9 | Substructure search | `smiles_is_substructure`, `smiles_find_substructure_matches` | `smiles_algorithms.h` |
| 10 | Ring perception and aromaticity | `smiles_detect_rings`, `smiles_detect_aromaticity`, `smiles_urf_*`, `smiles_atom_smallest_ring`, `smiles_bond_smallest_ring` | `smiles.h` |

::: tip Declarations
`smiles_degree_centrality`, `smiles_normalized_degree_centrality`,
`smiles_closeness_centrality`, `smiles_graph_entropy`, `smiles_count_chiral_centers`,
`smiles_chirality_entropy`, `smiles_total_entropy`, `smiles_is_substructure` and
`smiles_find_substructure_matches` are currently defined only inside the
`SMILES_ALGORITHMS_IMPLEMENTATION` block, without a prototype in the declaration
section. Call them from the translation unit that defines the implementation
macro (or declare them yourself in other translation units).
:::

The algorithms operate on the graph topology (atoms and bonds); most of them
ignore element and bond type. Chemical interpretations given below (linkers,
fragments, complexity) are heuristics, not validated predictors.

---

## 1. PageRank

Power-iteration PageRank on the undirected molecular graph:
`PR(v) = (1 − d)/N + d · Σ PR(u)/deg(u)` over the neighbours `u` of `v`. Highly
connected atoms, and atoms next to them, get higher scores.

### Example: Toluene

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    SmilesGraph* graph = smiles_parse("Cc1ccccc1"); /* Toluene */
    if (!graph) return 1;

    float* pagerank = calloc(graph->num_atoms, sizeof(float));

    /* damping = 0.85, at most 100 iterations, L1 tolerance 1e-6 */
    if (pagerank && smiles_molecular_pagerank(graph, pagerank, 0.85f, 100, 1e-6f)) {
        for (int i = 0; i < graph->num_atoms; i++) {
            printf("Atom %d: %.4f\n", i, pagerank[i]);
        }
        /* Aromatic carbon with the highest PageRank (-1 if none) */
        printf("Highest-PageRank aromatic carbon: %d\n",
               smiles_predict_reactive_site(graph, pagerank));
    }

    free(pagerank);
    smiles_graph_free(graph);
    return 0;
}
```

### Output

```
Atom 0: 0.0811   (methyl carbon, degree 1)
Atom 1: 0.2105   (ipso carbon, degree 3)
Atom 2: 0.1414
Atom 3: 0.1419
Atom 4: 0.1420
Atom 5: 0.1419
Atom 6: 0.1414
Highest-PageRank aromatic carbon: 1
```

`smiles_predict_reactive_site()` returns the aromatic carbon with the highest
PageRank. PageRank reflects connectivity only; it is not an electron-density
model. In toluene it selects the ipso carbon, whereas electrophilic substitution
actually occurs at the ortho/para positions, so do not use it as a reactivity
predictor without your own validation.

### API Reference

```c
bool smiles_molecular_pagerank(
    const SmilesGraph* graph,
    float* pagerank,        /* output [num_atoms], allocated by the caller */
    float damping,          /* out of [0, 1] falls back to 0.85 */
    int max_iterations,     /* <= 0 falls back to 100 */
    float tolerance         /* <= 0 falls back to 1e-6 */
);

int smiles_predict_reactive_site(const SmilesGraph* graph, const float* pagerank);
```

Complexity: O(k·(V + E)) for k iterations.

---

## 2. Betweenness Centrality

Brandes' algorithm: for each atom, the number of shortest paths between other
atom pairs that pass through it. Scores are raw (unnormalized) pair counts,
divided by 2 for the undirected graph, so they grow with molecule size.

### Example: Ibuprofen

```c
SmilesGraph* graph = smiles_parse("CC(C)Cc1ccc(cc1)C(C)C(=O)O"); /* Ibuprofen */

float* betweenness = calloc(graph->num_atoms, sizeof(float));
smiles_betweenness_centrality(graph, betweenness);

for (int i = 0; i < graph->num_atoms; i++) {
    printf("Atom %d: %.1f\n", i, betweenness[i]);
}

/* Atoms whose betweenness exceeds 1.5 x the mean, in index order */
int linkers[10];
int count = smiles_identify_linkers(graph, betweenness, linkers, 10, 1.5f);

printf("%d linker atoms:", count);
for (int i = 0; i < count; i++) {
    printf(" %d", linkers[i]);
}
printf("\n"); /* 4 linker atoms: 3 4 7 10 */

free(betweenness);
smiles_graph_free(graph);
```

`smiles_identify_linkers(graph, betweenness, linkers, max_linkers, threshold)`
returns at most `max_linkers` atoms whose score is greater than
`threshold × mean(betweenness)`, scanned in atom-index order (not sorted by score).

Complexity: O(V·E) time, O(V + E) memory per source.

---

## 3. Degree and Closeness Centrality

### Degree Centrality

`smiles_degree_centrality()` writes the raw degree (number of explicit bonds);
`smiles_normalized_degree_centrality()` divides it by `V − 1`.

```c
SmilesGraph* graph = smiles_parse("C(C)(C)(C)C"); /* Neopentane (star graph) */

float* degree = calloc(graph->num_atoms, sizeof(float));
smiles_normalized_degree_centrality(graph, degree);

for (int i = 0; i < graph->num_atoms; i++) {
    printf("Atom %d: %.4f\n", i, degree[i]);
}
/* Central C: 1.0000 (4 / 4); terminal C: 0.2500 (1 / 4) */

free(degree);
smiles_graph_free(graph);
```

### Closeness Centrality

`closeness(v) = (V − 1) / Σ dist(v, u)`, computed with one BFS per atom.

```c
SmilesGraph* graph = smiles_parse("C(C)(C)(C)C");
float* closeness = calloc(graph->num_atoms, sizeof(float));
smiles_closeness_centrality(graph, closeness);

int most_central = 0;
for (int i = 1; i < graph->num_atoms; i++) {
    if (closeness[i] > closeness[most_central]) {
        most_central = i;
    }
}

printf("Most central atom: %d (closeness = %.4f)\n",
       most_central, closeness[most_central]); /* atom 0, 1.0000 */

free(closeness);
smiles_graph_free(graph);
```

Complexity: degree O(V); closeness O(V·(V + E)). Hydrogens are implicit and not
part of the graph.

---

## 4. Clustering Coefficients

The local clustering coefficient `C(v) = 2·T(v) / (k(v)·(k(v) − 1))` counts the
triangles `T(v)` through atom `v`. In a molecular graph a triangle is a
three-membered ring, so clustering is non-zero only for atoms in 3-membered rings
(cyclopropane, epoxides, aziridines, cage compounds such as tetrahedrane).
Benzene and naphthalene have clustering 0.

```c
const char* molecules[] = {"C1CC1", "c1ccc2ccccc2c1", "CCCC"};

for (int m = 0; m < 3; m++) {
    SmilesGraph* graph = smiles_parse(molecules[m]);
    float* local = calloc(graph->num_atoms, sizeof(float));

    smiles_local_clustering_coefficient(graph, local);
    printf("%s: global = %.4f, transitivity = %.4f\n", molecules[m],
           smiles_global_clustering_coefficient(graph),
           smiles_transitivity(graph));

    free(local);
    smiles_graph_free(graph);
}
/* C1CC1: 1.0000 / 1.0000; naphthalene: 0.0000 / 0.0000; butane: 0.0000 / 0.0000 */
```

- `smiles_global_clustering_coefficient()` is the mean of the local coefficients.
- `smiles_transitivity()` is `3 × triangles / connected triples`.

Complexity: O(Σ deg(v)² · d_max), linear for bounded degree.

---

## 5. Community Detection

`smiles_detect_communities()` starts with every atom in its own community and
repeatedly moves each atom to the neighbouring community that holds more of its
neighbours than its current one (at most 100 sweeps), then renumbers the
communities `0..n−1`. This is a greedy local-move heuristic, closer to label
propagation than to the Louvain method: it does not evaluate the modularity gain
and has no aggregation phase. On small molecules it frequently merges the whole
molecule into a single community.

```c
SmilesGraph* graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* Aspirin */

int* communities = calloc(graph->num_atoms, sizeof(int));
int num_communities = smiles_detect_communities(graph, communities);

printf("Detected %d communities\n", num_communities); /* 1 for aspirin */
for (int i = 0; i < graph->num_atoms; i++) {
    printf("Atom %d: community %d\n", i, communities[i]);
}

free(communities);
smiles_graph_free(graph);
```

`smiles_modularity(graph, communities, num_communities)` scores a partition.

::: warning
`smiles_modularity()` currently divides the intra-community edge count by 2m
instead of m, so its result is offset (a single community gives −0.5 instead of
0). Compare partitions relative to each other only.
:::

Complexity: O(iterations · Σ deg²) for detection, O(V + E) for modularity.

---

## 6. Shortest Paths and Molecular Diameter

Distances are bond counts obtained by BFS. Unreachable atoms (other fragments of
a `.`-separated SMILES) get distance −1.

```c
SmilesGraph* graph = smiles_parse("c1ccc2ccccc2c1"); /* Naphthalene */
int n = graph->num_atoms;

printf("Diameter: %d bonds\n", smiles_molecular_diameter(graph)); /* 5 */
printf("Radius: %d bonds\n", smiles_molecular_radius(graph));     /* 3 */

/* All-pairs distances: flat n x n matrix, row-major */
int* distances = malloc((size_t)n * n * sizeof(int));
if (distances && smiles_all_pairs_distances(graph, distances) == 0) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("%2d ", distances[i * n + j]);
        }
        printf("\n");
    }
}

free(distances);
smiles_graph_free(graph);
```

| Function | Returns | Complexity |
|----------|---------|------------|
| `smiles_shortest_path_bfs(graph, source, distances)` | 0 on success, −1 on invalid input | O(V + E) |
| `smiles_all_pairs_distances(graph, distances)` | 0 / −1; `distances` is `V × V` row-major | O(V·(V + E)) |
| `smiles_eccentricity(graph, v)` | max distance from `v` | O(V + E) |
| `smiles_molecular_diameter(graph)` | max eccentricity | O(V·(V + E)) |
| `smiles_molecular_radius(graph)` | min eccentricity | O(V·(V + E)) |

---

## 7. Shannon Entropy of Atom Types

$$H = -\sum_{i} p_i \log_2(p_i)$$

where $p_i$ is the fraction of heavy atoms of element type $i$ (implicit
hydrogens are not counted).

```c
SmilesGraph* graph1 = smiles_parse("CCCCCCCCCC"); /* Decane */
printf("Decane: %.4f\n", smiles_molecular_entropy(graph1)); /* 0.0000 */

SmilesGraph* graph2 = smiles_parse("CCNOS");
printf("CCNOS: %.4f\n", smiles_molecular_entropy(graph2));  /* 1.9219 */
printf("Complexity: %s\n", smiles_classify_complexity(graph2)); /* "moderate" */

smiles_graph_free(graph1);
smiles_graph_free(graph2);
```

`smiles_classify_complexity(graph)` takes the graph (not an entropy value) and
returns a static string:

| Entropy (bits) | Category |
|----------------|----------|
| H < 1.0 | `"simple"` |
| 1.0 ≤ H < 2.0 | `"moderate"` |
| 2.0 ≤ H < 3.0 | `"drug-like"` |
| H ≥ 3.0 | `"complex"` |

Complexity: O(V).

---

## 8. Graph Entropy and Chirality Entropy

`smiles_graph_entropy()` is a degree-based information functional in the style
of Dehmer: with `f(v) = deg(v) + 1`, it returns
`−Σ (f(v)/Σf) · log2(f(v)/Σf)`. It grows with the number of atoms and only
weakly with branching.

```c
SmilesGraph* linear = smiles_parse("CCCCC");        /* 2.2955 */
SmilesGraph* branched = smiles_parse("CC(C)C(C)C"); /* 2.5000 */
SmilesGraph* cyclic = smiles_parse("C1CCCCC1");     /* 2.5850 */

printf("Linear: %.4f\n", smiles_graph_entropy(linear));
printf("Branched: %.4f\n", smiles_graph_entropy(branched));
printf("Cyclic: %.4f\n", smiles_graph_entropy(cyclic));

smiles_graph_free(linear);
smiles_graph_free(branched);
smiles_graph_free(cyclic);
```

- `smiles_count_chiral_centers()` counts atoms with an `@`/`@@` marker plus a
  heuristic estimate of unmarked carbons (three or more explicit neighbours and
  at least two or three distinct neighbour element types; constitution and
  symmetry are not checked). The heuristic over-counts: aspirin gives 3 and lactic acid
  `C[C@H](O)C(=O)O` gives 2.
- `smiles_chirality_entropy()` returns that count as bits (`n` centres, `2^n`
  stereoisomers); `smiles_total_entropy()` is graph entropy + chirality entropy.

Complexity: O(V + E).

---

## 9. Substructure Search

Backtracking subgraph matching. Atoms match when their element types are equal;
bonds match when their bond types are equal (so an aromatic query matches only
aromatic bonds). There is no SMARTS support.

```c
SmilesGraph* query = smiles_parse("c1ccccc1");        /* Benzene */
SmilesGraph* target = smiles_parse("c1ccc2ccccc2c1"); /* Naphthalene */

/* Note the argument order: query first, then target */
bool found = smiles_is_substructure(query, target);
printf("Benzene in naphthalene: %s\n", found ? "yes" : "no"); /* yes */

/* Counts the distinct target atoms onto which query atom 0 can be mapped
   in a complete match (not distinct embeddings) */
int matches[10];
int count = smiles_find_substructure_matches(query, target, matches, 10);
printf("Matches: %d\n", count);

smiles_graph_free(query);
smiles_graph_free(target);
```

Complexity: exponential in the query size in the worst case; fast for small
queries in practice.

---

## 10. Ring Perception and Aromaticity (core)

Ring perception runs when `SMILES_PARSE_DETECT_RINGS` (`0x02`) is set, for
example with `smiles_parse_ex(smiles, SMILES_PARSE_FULL_VALIDATION)`, or by calling
`smiles_detect_rings(graph)` on a parsed graph. It computes:

- a **minimum cycle basis** (SSSR) in `graph->ring_count`, `graph->ring_sizes`
  and `graph->ring_atoms` (each ring an ordered cycle). The ring count equals the
  cyclomatic number `E − V + C` (C = connected components). There is no ring-size
  limit;
- the **relevant cycles** (the union of all minimum cycle bases; Vismara, 1997)
  grouped into **Unique Ring Families** (Kolodzik, Urbaczek & Rarey, 2012; the
  same definition as RingDecomposerLib), read through the `smiles_urf_*`
  accessors;
- exact **smallest-ring membership** per atom and per bond.

An SSSR is not unique in general (bicyclo[2.2.2]octane has three six-membered
rings, any two of which form an SSSR). libsml chooses it deterministically, but
only the URFs, the relevant cycles and the smallest-ring sizes are canonical and
independent of atom order; use those for order-invariant features.

`smiles_detect_aromaticity()` (flag `0x04`) then applies Hückel's rule
(2, 6, 10 or 14 π electrons) to the relevant cycles of size 3 to 8 of every URF.
A candidate cycle must contain at least one aromatic bond, and every atom not
written as aromatic must be sp2-capable in it (a carbon needs a double bond in
the cycle or an exocyclic double bond; a heteroatom needs fewer than four
neighbours). Aromaticity written in the SMILES is never removed, only extended;
a Kekulé structure without any aromatic bond (e.g. `C1=CC=CC=C1`) is therefore
not converted to aromatic. At most `SMILES_AROMATIC_CYCLE_CAP` (default 1000)
cycles are tested per URF; `smiles_aromaticity_is_approximate()` reports when
that cap was hit.

### Example

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#include <stdio.h>

int main(void) {
    const char* smiles[] = {"c1ccc2ccccc2c1", "C12CCC(CC1)CC2"};

    for (int m = 0; m < 2; m++) {
        /* 0x07: valence + ring perception + aromaticity */
        SmilesGraph* g = smiles_parse_ex(smiles[m], SMILES_PARSE_FULL_VALIDATION);
        if (!g) continue;

        printf("%s: %d SSSR rings, %d URFs\n", smiles[m], g->ring_count,
               smiles_urf_count(g));

        for (int u = 0; u < smiles_urf_count(g); u++) {
            const int* atoms = NULL;
            int n_atoms = smiles_urf_atoms(g, u, &atoms);
            printf("  URF %d: size %d, %.0f relevant cycle(s), %d atoms\n",
                   u, smiles_urf_size(g, u), smiles_urf_cycle_count(g, u), n_atoms);
        }

        int aromatic = 0;
        for (int i = 0; i < g->num_atoms; i++) {
            if (g->atoms[i].is_aromatic == SMILES_AROMATIC_TRUE) aromatic++;
        }
        printf("  aromatic atoms: %d/%d, smallest ring at atom 0: %d\n",
               aromatic, g->num_atoms, smiles_atom_smallest_ring(g, 0));

        smiles_graph_free(g);
    }
    return 0;
}
```

Output:

```
c1ccc2ccccc2c1: 2 SSSR rings, 2 URFs
  URF 0: size 6, 1 relevant cycle(s), 6 atoms
  URF 1: size 6, 1 relevant cycle(s), 6 atoms
  aromatic atoms: 10/10, smallest ring at atom 0: 6
C12CCC(CC1)CC2: 2 SSSR rings, 3 URFs
  URF 0: size 6, 1 relevant cycle(s), 6 atoms
  URF 1: size 6, 1 relevant cycle(s), 6 atoms
  URF 2: size 6, 1 relevant cycle(s), 6 atoms
  aromatic atoms: 0/8, smallest ring at atom 0: 6
```

### Ring API (smiles.h)

| Function | Returns |
|----------|---------|
| `smiles_detect_rings(graph)` | `true` on success (`ring_info` stays NULL for acyclic graphs) |
| `smiles_urf_count(graph)` | number of URFs |
| `smiles_urf_size(graph, urf)` | ring size shared by every cycle of the URF |
| `smiles_urf_atoms(graph, urf, &atoms)` / `smiles_urf_bonds(graph, urf, &edges)` | atoms / CSR bond slots covered by the URF |
| `smiles_urf_cycle_count(graph, urf)` | number of relevant cycles (`double`) |
| `smiles_urf_enumerate_cycles(graph, urf, max, callback, ctx)` | enumerates the relevant cycles as ordered atom lists |
| `smiles_atom_urfs(graph, atom, &urfs)` | URFs containing an atom |
| `smiles_atom_smallest_ring(graph, atom)` | smallest ring size through the atom, 0 if acyclic |
| `smiles_bond_smallest_ring(graph, u, v)` | smallest ring size through the bond, 0 for a non-ring bond |
| `smiles_detect_aromaticity(graph)` | `true` on success; sets `atoms[i].is_aromatic` |
| `smiles_aromaticity_is_approximate(graph)` | `true` if the per-URF cycle cap was reached |

Complexity: O(V + E) for acyclic graphs; for ring systems with cyclomatic number
≥ 2 see the `@complexity` note of `smiles_detect_rings` in `include/smiles.h`
(polynomial in the ring-system size).

---

## Complexity Summary

| Algorithm | Complexity |
|-----------|------------|
| PageRank | O(k·(V + E)), k iterations |
| Betweenness (Brandes) | O(V·E) |
| Degree | O(V) |
| Closeness | O(V·(V + E)) |
| Clustering, transitivity | O(Σ deg² · d_max) |
| Community detection | O(iterations · Σ deg²) |
| BFS from one atom, eccentricity | O(V + E) |
| All-pairs distances, diameter, radius | O(V·(V + E)) |
| Shannon entropy | O(V) |
| Graph entropy | O(V) |
| Substructure search | exponential worst case |
| Ring perception, aromaticity | see section 10 |

No canonical throughput figures exist for these algorithms; see
`benchmarks/CANONICAL_RESULTS.md` for the measured parse and ring-perception
throughput.

---

## Complete Example: Multi-Algorithm Analysis

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"
#include <stdio.h>
#include <stdlib.h>

static void analyze(const char* name, const char* smiles) {
    printf("=== %s (%s) ===\n", name, smiles);

    SmilesGraph* graph = smiles_parse_ex(smiles, SMILES_PARSE_FULL_VALIDATION);
    if (!graph) {
        printf("ERROR: Failed to parse\n\n");
        return;
    }
    int n = graph->num_atoms;
    float* scores = calloc(n, sizeof(float));
    int* communities = calloc(n, sizeof(int));
    if (!scores || !communities) {
        free(scores);
        free(communities);
        smiles_graph_free(graph);
        return;
    }

    smiles_molecular_pagerank(graph, scores, 0.85f, 100, 1e-6f);
    printf("Highest-PageRank aromatic carbon: %d\n",
           smiles_predict_reactive_site(graph, scores));

    smiles_betweenness_centrality(graph, scores);
    int top = 0;
    for (int i = 1; i < n; i++) {
        if (scores[i] > scores[top]) top = i;
    }
    printf("Highest betweenness: atom %d (%.1f)\n", top, scores[top]);

    printf("Global clustering: %.4f\n", smiles_global_clustering_coefficient(graph));
    printf("Communities: %d\n", smiles_detect_communities(graph, communities));
    printf("Diameter: %d, radius: %d\n",
           smiles_molecular_diameter(graph), smiles_molecular_radius(graph));
    printf("Shannon entropy: %.4f (%s)\n",
           smiles_molecular_entropy(graph), smiles_classify_complexity(graph));
    printf("Graph entropy: %.4f\n", smiles_graph_entropy(graph));
    printf("Rings (SSSR): %d, URFs: %d\n\n", graph->ring_count, smiles_urf_count(graph));

    free(scores);
    free(communities);
    smiles_graph_free(graph);
}

int main(void) {
    analyze("Benzene", "c1ccccc1");
    analyze("Aspirin", "CC(=O)Oc1ccccc1C(=O)O");
    analyze("Caffeine", "CN1C=NC2=C1C(=O)N(C(=O)N2C)C");
    return 0;
}
```

---

## References

1. **Page, Brin, Motwani & Winograd** (1999): The PageRank citation ranking. *Stanford InfoLab Technical Report*
2. **Freeman** (1977): Betweenness centrality. *Sociometry* 40:35-41
3. **Brandes** (2001): A faster algorithm for betweenness centrality. *J. Math. Sociol.* 25:163-177
4. **Watts & Strogatz** (1998): Clustering coefficients. *Nature* 393:440-442
5. **Blondel et al.** (2008): Louvain method. *J. Stat. Mech.* P10008 (reference for modularity optimization; libsml implements a simpler heuristic)
6. **Shannon** (1948): Information theory. *Bell System Tech. J.* 27:379-423
7. **Dehmer** (2008): Information processing in complex networks: graph entropy and information functionals. *Appl. Math. Comput.* 201:82-94
8. **Vismara** (1997): Union of all the minimum cycle bases of a graph. *Electron. J. Combin.* 4:R9, doi:10.37236/1294
9. **Kolodzik, Urbaczek & Rarey** (2012): Unique Ring Families. *J. Chem. Inf. Model.* 52:2013-2021, doi:10.1021/ci200629w
10. **Flachsenberg et al.** (2017): RingDecomposerLib. *J. Chem. Inf. Model.* 57:122-126, doi:10.1021/acs.jcim.6b00736
11. **Hückel** (1931): Aromaticity theory. *Z. Physik* 70:204-286

---

## Next Steps

- [Molecular Properties Guide](/guide/molecular-properties) - Descriptor calculations
- [API Reference](/api/reference) - Function signatures
- [Examples](/examples/) - Working code samples
