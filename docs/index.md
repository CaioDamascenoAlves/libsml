# libsml

**High-performance SMILES parser library in C99**

libsml is a blazingly fast, header-only SMILES parser that outperforms industry-standard tools by over 100×. Built for cheminformatics, drug discovery, and computational chemistry applications.

## Why libsml?

### Performance First
- **1.36M mol/s** throughput on Tox21 dataset
- **123× faster** than RDKit with sanitization
- **21× faster** than RDKit without sanitization
- Zero-copy tokenizer with DFA state machine

### Zero Dependencies
- Pure C99 standard library
- Header-only design (stb-style)
- No external dependencies
- Easy integration

### Multilingual & Accessible
- Error messages in **3 languages** (en, pt-BR, es)
- Screen reader compatible
- Semantic structure descriptions
- Educational-friendly API

### Memory Efficient
- CSR (Compressed Sparse Row) graph representation
- Data-oriented design
- Minimal allocations
- Validated with valgrind (0 leaks)

## Quick Start

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Parse ethanol
    SmilesGraph* graph = smiles_parse("CCO");
    
    if (graph == NULL) {
        SmilesError err = smiles_get_last_error(NULL);
        printf("Error: %s\n", smiles_strerror(err, "en"));
        return 1;
    }
    
    // Get accessible description
    char* desc = smiles_describe_structure(graph, "en");
    printf("%s\n", desc); 
    // Output: "Molecule with 3 atoms: 2 carbons, 1 oxygen. Linear chain"
    
    free(desc);
    smiles_graph_free(graph);
    return 0;
}
```

Compile and run:
```bash
gcc -std=c99 -O2 -o example example.c
./example
```

## Benchmark Results

Performance on Tox21 dataset (7,831 molecules):

| Library | Throughput | Speedup | Method |
|---------|------------|---------|--------|
| RDKit (sanitized) | 11,003 mol/s | 1× | Python API |
| RDKit (unsanitized) | 64,890 mol/s | 5.9× | Python API |
| **libsml** | **1,358,892 mol/s** | **123×** | Pure C |

Hardware: AMD Ryzen 5 5500U (6C/12T, Zen 2), 20GB RAM, GCC 13.3.0, -O3 -march=native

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
- [ ] Canonicalization (in progress)
- [ ] SSSR detection
- [ ] Aromaticity detection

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
