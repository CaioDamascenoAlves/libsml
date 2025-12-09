# Getting Started

## Installation

libsml is a header-only library. Simply include the header file in your project:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

### Requirements

- C99-compliant compiler (GCC, Clang, MSVC)
- Standard C library
- No external dependencies

## Quick Start

### Basic Parsing

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Parse a simple molecule (ethanol)
    SmilesGraph* graph = smiles_parse("CCO");
    
    if (graph == NULL) {
        fprintf(stderr, "Failed to parse SMILES\n");
        return 1;
    }
    
    printf("Parsed molecule with %zu atoms\n", graph->num_atoms);
    printf("Number of bonds: %zu\n", graph->num_edges);
    
    smiles_graph_free(graph);
    return 0;
}
```

### Compile and Run

```bash
gcc -std=c99 -O2 -o example example.c
./example
```

Output:
```
Parsed molecule with 3 atoms
Number of bonds: 2
```

## Error Handling

libsml provides multilingual error messages:

```c
SmilesGraph* graph = smiles_parse("C(C)(C)(C)(C)C"); // Invalid: hypervalent carbon

if (graph == NULL) {
    SmilesError error = smiles_get_last_error(NULL);
    
    // Get error in English
    const char* msg_en = smiles_strerror(error, "en");
    printf("EN: %s\n", msg_en);
    
    // Get error in Portuguese
    const char* msg_pt = smiles_strerror(error, "pt-BR");
    printf("PT: %s\n", msg_pt);
    
    // Get error in Spanish
    const char* msg_es = smiles_strerror(error, "es");
    printf("ES: %s\n", msg_es);
}
```

## Common Use Cases

### 1. Molecule Validation

```c
bool is_valid_smiles(const char* smiles) {
    SmilesGraph* graph = smiles_parse(smiles);
    bool valid = (graph != NULL);
    if (valid) {
        smiles_graph_free(graph);
    }
    return valid;
}
```

### 2. Atom Counting

```c
void count_atoms(const char* smiles) {
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) return;
    
    for (size_t i = 0; i < graph->num_atoms; i++) {
        printf("Atom %zu: type=%d\n", i, graph->atoms[i].type);
    }
    
    smiles_graph_free(graph);
}
```

### 3. Graph Analysis

```c
void analyze_graph(const char* smiles) {
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) return;
    
    printf("Atoms: %zu\n", graph->num_atoms);
    printf("Bonds: %zu\n", graph->num_edges);
    
    // Access CSR representation
    for (size_t i = 0; i < graph->num_atoms; i++) {
        size_t degree = graph->row_ptr[i+1] - graph->row_ptr[i];
        printf("Atom %zu has degree %zu\n", i, degree);
    }
    
    smiles_graph_free(graph);
}
```

## Performance Tips

### 1. Reuse Parser State (Future Feature)

Currently each parse creates a new graph. For batch processing:

```c
// Parse multiple molecules
const char* molecules[] = {"CCO", "c1ccccc1", "CC(C)C"};
for (int i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse(molecules[i]);
    if (g) {
        // Process...
        smiles_graph_free(g);
    }
}
```

### 2. Memory Management

Always free graphs after use:

```c
SmilesGraph* graph = smiles_parse("CCO");
// ... use graph ...
smiles_graph_free(graph); // Important!
```

### 3. Compilation Flags

For maximum performance:

```bash
gcc -std=c99 -O3 -march=native -mtune=native -flto -o fast example.c
```

## Next Steps

- Read the [Architecture](/architecture/design) guide
- Explore [Accessibility Features](/guide/accessibility)
- Check out [Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples)
- Run [Benchmarks](/benchmarks/datasets)

## Support

- GitHub Issues: [Report a bug](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentation: [VitePress Site](https://caio.dev/libsml)
- License: MIT
