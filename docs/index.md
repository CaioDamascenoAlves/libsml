# libsml

**High-performance SMILES parser library in C99**

libsml is a header-only C99 SMILES parser that builds compact CSR molecular graphs. On matching work levels it is 19–59× faster than RDKit and ~22× faster than OpenBabel ([`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)). Built for cheminformatics, drug discovery, and computational chemistry applications.

## Why libsml?

### Performance First
- **Up to 5.0M mol/s** parsing SMILES → CSR graph (12 threads; 0.83M mol/s single-thread)
- **19–59× faster** than RDKit (syntactic parse to full validated pipeline †)
- **Compact graphs**: ~1.9 KB per molecule held in memory, vs ~23 KB in RDKit and ~14 KB in OpenBabel
- **Data-Oriented Design**: contiguous CSR / Structure-of-Arrays layout (4.32% cache-miss rate vs 20.41% for RDKit)

## Benchmark Results

Performance on ChEMBL Full dataset (2.85M molecules):

| Stage (100% parse success) | 1 thread | 12 threads |
|----------------------------|----------|------------|
| Parse → CSR graph (syntactic) | 0.83M mol/s | **5.04M mol/s** |
| Parse + valence validation (default) | 0.63M mol/s | 3.77M mol/s |
| + Ring perception (SSSR) † | 0.44M mol/s | 2.80M mol/s |
| Full (+ rings + aromaticity) † | 0.42M mol/s | 2.70M mol/s |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

vs **RDKit 2025.09.3** (Tox21, single-thread): ~19× at syntactic parsing (`sanitize=False`), ~59× at the full validated pipeline (`sanitize=True`, provisional †). vs **OpenBabel 3.1.0** `readstring`: ~22× (full pipeline, provisional †). Reproducible in [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md).

An experimental SWAR tokenizer in `vme/` (not part of the headers; no graph, no chemical validation) reaches ~17.6M mol/s, with a SIMD boundary scan at ~99–106M mol/s; both are measured by `benchmark_hybrid_full` (4 OpenMP threads) and are not parse throughput.

Hardware: AMD Ryzen 5 5500U (6 cores / 12 threads, AVX2), 15 GB RAM, Linux 6.12, GCC `-O3 -march=native -flto`

## Features

### Core Parsing
- [x] Organic atoms (C, N, O, S, P, etc.)
- [x] Aromatic atoms (lowercase: c, n, o, etc.)
- [x] Bond types (-, =, #, :)
- [x] Ring closures (1-9, %10-%99)
- [x] Branches ()
- [x] CSR graph output

### Advanced Features
- [x] Valence validation
- [x] Error position tracking
- [x] Stereochemistry parsing (tetrahedral `@`/`@@`, E/Z `/` `\`)
- [x] Multi-fragment SMILES (`.` separator)
- [x] **Ring perception**: true minimum cycle basis (SSSR), Relevant Cycles and Unique Ring Families; canonical, atom-order independent, no ring size limit; 0 divergences vs RingDecomposerLib on 2,854,815 ChEMBL 36 molecules
- [x] **Aromaticity** (Hückel 4n+2 rule on relevant cycles of sizes 3–8, sp2 precondition): 99.84% aromatic-atom agreement with RDKit on ChEMBL 36
- [x] Canonicalization (Morgan algorithm; experimental, `smiles_algorithms.h`)


### Molecular Properties (ADME, `smiles_properties.h`)
- [x] LogP (simplified element-count model derived from Wildman-Crippen) - r² = 0.75 vs RDKit
- [x] TPSA calculation (Ertl algorithm) - r² = 0.9985 vs RDKit
- [x] Molecular weight - r² = 0.93 vs RDKit
- [x] H-bond donors/acceptors - r² > 0.89 vs RDKit
- [x] Lipinski Rule of Five validation

r² values: 38-molecule validation set, [`benchmarks/results/statistics_summary.json`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/results/statistics_summary.json) (measured before the ring perception rewrite).

### Internationalization
- [x] Multilingual errors (en, pt-BR, es)
- [x] Semantic descriptions
- [x] Screen reader support
- [x] Educational examples

## Documentation

- [Getting Started](getting-started) - Installation and first steps
- [Architecture](architecture/design) - Internal design and algorithms
- [Accessibility](guide/accessibility) - i18n and a11y features
- [API Reference](api/reference) - Complete function documentation
- [Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples) - Code samples

## Use Cases

### ADME Property Calculation
```c
// Calculate drug-like properties for virtual screening (smiles_properties.h)
SmilesGraph* aspirin = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

float logp = smiles_calculate_logp(aspirin);      // 1.11
float tpsa = smiles_calculate_tpsa(aspirin);      // 63.60 Ų
float mw = smiles_calculate_molecular_weight(aspirin); // 186.21 Da
int hbd = smiles_count_hbd(aspirin);               // 1
int hba = smiles_count_hba(aspirin);               // 4

if (smiles_lipinski_rule_of_five(aspirin).passes) {
    printf("Drug-like molecule (passes Lipinski Ro5)\n");
}

smiles_graph_free(aspirin);
```

### Drug Discovery
```c
// Screen large chemical libraries
for (int i = 0; i < num_compounds; i++) {
    SmilesGraph* g = smiles_parse(database[i]);
    if (g && passes_filter(g)) {
        candidates[num_candidates++] = g;
    }
}
```

### Educational Tools
```c
// Chemistry learning app with multilingual support (smiles_i18n.h)
SmilesGraph* molecule = smiles_parse(student_input);
if (!molecule) {
    SmilesError err = smiles_get_last_error(NULL);
    show_error(smiles_strerror(err, "pt-BR")); // Portuguese
}
```

### Accessibility
```c
// Screen reader compatible chemistry software (smiles_i18n.h)
char* description = smiles_describe_structure(graph, "en");
speak_to_screen_reader(description);
// Reads: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"
```

## Installation

libsml is header-only. To parse SMILES into CSR graphs, `smiles.h` alone is enough; the opt-in modules (`smiles_algorithms.h`, `smiles_properties.h`, `smiles_i18n.h`) live next to it in `include/`:

```bash
wget https://raw.githubusercontent.com/CaioDamascenoAlves/libsml/master/include/smiles.h
```

Or add as git submodule:

```bash
git submodule add https://github.com/CaioDamascenoAlves/libsml vendor/libsml
```

## Project Status

- **Version**: 0.1.0 (released 2026-10-13)
- **License**: MIT
- **Status**: Active development
- **Tests**: 100% passing
- **Memory**: 0 leaks (valgrind verified)

## Community

- **GitHub**: [CaioDamascenoAlves/libsml](https://github.com/CaioDamascenoAlves/libsml)
- **Issues**: [Report bugs](https://github.com/CaioDamascenoAlves/libsml/issues)
- **Discussions**: [Ask questions](https://github.com/CaioDamascenoAlves/libsml/discussions)

## Contributing

Contributions welcome! See [CONTRIBUTING.md](https://github.com/CaioDamascenoAlves/libsml/blob/master/CONTRIBUTING.md)

## Citation

If you use libsml in research, please cite:

```bibtex
@software{libsml2026,
  author = {Damasceno Alves, Caio},
  title = {libsml: a minimalist header-only C99 library for SMILES parsing},
  version = {0.1.0},
  year = {2026},
  url = {https://github.com/CaioDamascenoAlves/libsml}
}
```

## License

MIT License - see [LICENSE](https://github.com/CaioDamascenoAlves/libsml/blob/master/LICENSE)

---

**Made with focus on performance, accessibility, and education** 
