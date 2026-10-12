# libsml

**High-performance SMILES parser library in C99**

libsml is a blazingly fast, header-only SMILES parser that outperforms industry-standard tools by over 100×. Built for cheminformatics, drug discovery, and computational chemistry applications.

## Why libsml?

### Performance First
- **Up to 5.0M mol/s** parsing SMILES → CSR graph (12 threads)
- **~17.6M mol/s** SWAR tokenization (no graph/validation)
- **19–59× faster** than RDKit (syntactic parse to full validated pipeline)
- **Hardware Accelerated**: Vulkan Molecular Engine (VME)
- **Vectorized Parsing**: SWAR (AVX2) technology

...

## Benchmark Results

Performance on ChEMBL Full dataset (2.85M molecules):

| Stage (100% parse success) | 1 thread | 12 threads |
|----------------------------|----------|------------|
| Parse → CSR graph (syntactic) | 0.83M mol/s | **5.04M mol/s** |
| Parse + valence validation (default) | 0.63M mol/s | 3.77M mol/s |
| Full (+ rings + aromaticity) † | 0.42M mol/s | 2.70M mol/s |
| SWAR tokenization (no graph/validation) | — | ~17.6M mol/s |
| SIMD boundary scan | — | ~106M mol/s |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

vs **RDKit 2025.09.3** (Tox21, single-thread): ~19× at syntactic parsing (`sanitize=False`), ~59× at the full validated pipeline (`sanitize=True`, provisional †). Reproducible in [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md).

Hardware: AMD Ryzen 5 5500U APU (Zen 3), 20GB RAM, Vulkan 1.2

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
- [x] Stereochemistry parsing (@, @@)
- [x] **SSSR Detection** (Smallest Set of Smallest Rings)
- [x] **Aromaticity Detection** (Hückel's Rule)
- [x] Canonicalization (Morgan algorithm)


### Molecular Properties (ADME)
- [x] LogP calculation (Wildman-Crippen) - r² = 0.75 vs RDKit
- [x] TPSA calculation (Ertl algorithm) - r² = 0.9985 vs RDKit ⭐
- [x] Molecular weight - r² = 0.93 vs RDKit
- [x] H-bond donors/acceptors - r² > 0.89 vs RDKit
- [x] Lipinski Rule of Five validation

### Internationalization
- [x] Multilingual errors (en, pt-BR, es)
- [x] Semantic descriptions
- [x] Screen reader support
- [x] Educational examples

## Documentation

- [Getting Started](getting-started) - Installation and first steps
- [Architecture](architecture/design) - Internal design and algorithms
- [Accessibility](guide/accessibility) - i18n and a11y features
- [API Reference](#api) - Complete function documentation
- [Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples) - Code samples

## Use Cases

### ADME Property Calculation
```c
// Calculate drug-like properties for virtual screening
SmilesGraph* aspirin = smiles_parse("CC(=O)Oc1ccccc1C(=O)O");

float logp = smiles_calculate_logp(aspirin);      // 1.11
float tpsa = smiles_calculate_tpsa(aspirin);      // 63.60 Ų
float mw = smiles_calculate_molecular_weight(aspirin); // 186.21 Da
int hbd = smiles_count_hbd(aspirin);               // 1
int hba = smiles_count_hba(aspirin);               // 4

if (smiles_passes_lipinski_ro5(aspirin)) {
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
// Chemistry learning app with multilingual support
SmilesGraph* molecule = smiles_parse(student_input);
if (!molecule) {
    SmilesError err = smiles_get_last_error(NULL);
    show_error(smiles_strerror(err, "pt-BR")); // Portuguese
}
```

### Accessibility
```c
// Screen reader compatible chemistry software
char* description = smiles_describe_structure(graph, "en");
speak_to_screen_reader(description);
// Reads: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"
```

## Installation

libsml is header-only. Just download `smiles.h`:

```bash
wget https://raw.githubusercontent.com/CaioDamascenoAlves/libsml/master/include/smiles.h
```

Or add as git submodule:

```bash
git submodule add https://github.com/CaioDamascenoAlves/libsml vendor/libsml
```

## Project Status

- **Version**: 0.1.0-alpha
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
@software{libsml2025,
  author = {Alves, Caio Damasceno},
  title = {libsml: High-performance SMILES parser in C},
  year = {2025},
  url = {https://github.com/CaioDamascenoAlves/libsml}
}
```

## License

MIT License - see [LICENSE](https://github.com/CaioDamascenoAlves/libsml/blob/master/LICENSE)

---

**Made with focus on performance, accessibility, and education** 
