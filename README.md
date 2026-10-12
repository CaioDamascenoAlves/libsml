# libsml

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![C Standard](https://img.shields.io/badge/C-C99-blue.svg)]()

A minimalist, high-performance, zero-dependency C99 library for parsing SMILES
notation into molecular graphs. Header-only, in the stb style.

libsml is built around **Data-Oriented Design**: molecules are stored in a
contiguous **Compressed Sparse Row** (CSR) graph with a Structure-of-Arrays
layout, and text is tokenized with an AVX2 **SWAR** (SIMD Within A Register)
scanner. The result is a parser that is 19–59× faster than RDKit and 22× faster
than OpenBabel on the same data, while agreeing with RDKit on the structure of
every molecule both toolkits parse.

## Quickstart

Copy `include/smiles.h` into your project — that is the whole dependency.

```c
#define SMILES_IMPLEMENTATION   /* in exactly one .c file */
#include "smiles.h"
#include <stdio.h>

int main(void) {
    SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");  /* aspirin */
    if (!g) return 1;

    /* CSR stores each bond twice (once per direction); the chemical
     * bond count is num_edges / 2. */
    printf("%d heavy atoms, %d bonds\n", g->num_atoms, g->num_edges / 2);

    smiles_graph_free(g);
    return 0;
}
```

```
$ cc -O2 example.c -o example && ./example
13 heavy atoms, 13 bonds
```

`smiles_parse` defaults to fast valence-only validation. Ring perception and
aromaticity are opt-in, since ring perception adds measurable cost (about half the throughput with the previous implementation; re-measurement pending):

```c
SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1",   /* naphthalene */
                                 SMILES_PARSE_FULL_VALIDATION);
printf("%d rings\n", g->ring_count);   /* 2 */
```

## Ring perception

`smiles_detect_rings` computes a true minimum cycle basis (SSSR) that is
deterministic and independent of atom order up to Weisfeiler-Lehman symmetry,
plus the Relevant Cycles and Unique Ring Families (URFs) of the molecule
(`smiles_urf_*`, `smiles_atom_urfs`). `smiles_atom_smallest_ring` and
`smiles_bond_smallest_ring` return the exact smallest ring size, and
`smiles_urf_enumerate_cycles` streams the cycles of a family in O(n) memory.
There are no limits on ring size or count, and the decomposition is iterative.
On ChEMBL 36 (2,854,815 molecules) the results show 0 divergences against
RingDecomposerLib (number of URFs, relevant cycles, URF atom and bond sets).
See [`benchmarks/ring_oracle/README.md`](benchmarks/ring_oracle/README.md) and
[`NOTICE`](NOTICE) for the method and attribution.

## Performance

Measured on an AMD Ryzen 5 5500U (6 cores / 12 threads, AVX2), GCC
`-O3 -march=native -flto`. Every number below is reproducible from
[`benchmarks/CANONICAL_RESULTS.md`](benchmarks/CANONICAL_RESULTS.md), the
project's single source of truth for performance figures.

**Parsing throughput** (ChEMBL 36, 2,854,815 molecules, 100% parsed):

| Validation level | 1 thread | 12 threads |
|---|---|---|
| Syntactic (builds full CSR graph) | 0.83 M mol/s | **5.0 M mol/s** |
| + valence (`smiles_parse` default) | 0.63 M mol/s | 3.77 M mol/s |
| + ring perception (SSSR) † | 0.44 M mol/s | 2.80 M mol/s |
| Full (+ Hückel aromaticity) † | 0.42 M mol/s | 2.70 M mol/s |

† Pending re-measurement. These rows were measured with the previous ring
perception, which returned a DFS fundamental cycle basis instead of a true
SSSR (wrong ring sizes in fused systems). The corrected implementation (minimum
cycle basis + Unique Ring Families, see `design/specs/`) does more work and will
be re-benchmarked on an idle machine; until then, treat both rows and the full-pipeline speedups
below as provisional.

Single-thread figures are stable (±1–2%); 12-thread figures carry more variance
and are best read directionally. An isolated SWAR **tokenizer** (which does not
build the graph) reaches ~17.6 M mol/s — a strictly cheaper operation, not to be
confused with full parsing.

**Versus other toolkits** (Tox21, single thread, matching work levels):

| Comparison | libsml | reference | speedup |
|---|---|---|---|
| Syntactic vs RDKit `sanitize=False` | 1,350,000 | 69,694 | 19× |
| Full vs RDKit `sanitize=True` † | 700,000 | 11,775 | 59× |
| Full vs OpenBabel `readstring` † | 700,000 | 31,473 | 22× |

The speedup traces to memory locality, confirmed with hardware counters on the
same 100k molecules: libsml shows a **4.32%** cache-miss rate against RDKit's
**20.41%**, and executes 1.90 instructions/cycle against 1.58. Held in memory,
each molecule costs ~**1.9 KB** in libsml versus ~23 KB in RDKit (12.5×) and
~14 KB in OpenBabel (7.5×).

## Correctness

Speed means nothing without fidelity. Correctness is judged by toolkit-independent
invariants — heavy-atom count and bond count — never by comparing canonical SMILES
strings (each toolkit canonicalizes differently). On 107,819 molecules from Tox21
and ChEMBL that both libsml and RDKit parse, the two agree on atom and bond counts
in **100.0000%** of cases. See
[`benchmarks/correctness_vs_rdkit.py`](benchmarks/correctness_vs_rdkit.py).

## Modules

The library is a lean core plus three opt-in, header-only modules. To just parse
SMILES, copy `smiles.h` alone.

| Header | Purpose | Implementation guard |
|---|---|---|
| `smiles.h` (core) | tokenizer, parser, CSR graph, valence, SSSR, aromaticity | `SMILES_IMPLEMENTATION` |
| `smiles_algorithms.h` | PageRank, betweenness, clustering, Louvain, shortest paths, Morgan canonicalization, substructure search | `SMILES_ALGORITHMS_IMPLEMENTATION` |
| `smiles_properties.h` | LogP, TPSA, molecular weight, Lipinski, hybridization | `SMILES_PROPERTIES_IMPLEMENTATION` |
| `smiles_i18n.h` | localized error strings (EN/PT-BR/ES) and screen-reader structure descriptions | `SMILES_I18N_IMPLEMENTATION` |

Each opt-in header `#include`s `smiles.h` for the core types. Define each
`..._IMPLEMENTATION` macro in exactly one translation unit (stb convention).

```c
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "smiles_properties.h"     /* pulls in smiles.h */

float logp = smiles_calculate_logp(g);
float tpsa = smiles_calculate_tpsa(g);
```

## Building and testing

```bash
git clone https://github.com/CaioDamascenoAlves/libsml.git
cd libsml

make test        # unit tests under AddressSanitizer + UBSan
make bench-parse # build the parsing benchmark
build/benchmarks/benchmark_parse benchmarks/datasets/chembl/chembl_smiles_only.txt 0x00 12
```

The benchmark scripts that compare against RDKit and OpenBabel live in
`benchmarks/` (`rdkit_baseline.py`, `correctness_vs_rdkit.py`); they require
those toolkits installed and are optional.

## Limitations

- **Valence validation is deliberately permissive** by default (it favors
  throughput). It accepts some structures RDKit rejects during sanitization;
  applications needing strict valence must handle this explicitly.
- **Canonicalization** (Morgan) is functional but experimental for highly
  symmetric graphs, where CANGEN tie-breaking is needed for guaranteed uniqueness.
- **Substructure search** does not yet use VF2 optimizations.

## Roadmap

The current focus is the parser and its validated chemistry. Planned next:

- **Quantized GNN inference** (1.58-bit / BitNet) directly over the CSR
  representation for property prediction (e.g., toxicity), without leaving the
  library's native format.
- A **Vulkan compute backend** for that GNN — dense ternary matrix multiply is
  compute-bound and stands to benefit from the GPU (unlike cheap scalar
  descriptors, which are transfer-bound).
- Billion-scale validation on ZINC20 to characterize memory-bandwidth behavior.
- CANGEN tie-breaking for robust canonicalization.

## Documentation

- [Getting started (PT-BR)](docs/pt-BR/getting-started.md)
- [Known limitations (PT-BR)](docs/pt-BR/guide/limitacoes.md)
- [API reference](docs/api/reference.md)
- [Contributing](CONTRIBUTING.md)
- [Roadmap](ROADMAP.md)
- [Changelog](CHANGELOG.md)

## Citation

If you use libsml in academic work, please cite the repository:

```
Caio Damasceno Alves. libsml: A minimalist high-performance C library for SMILES parsing.
https://github.com/CaioDamascenoAlves/libsml
```

## License

MIT. See [LICENSE](LICENSE).
