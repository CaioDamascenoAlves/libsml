# Examples

Real-world code examples for libsml.

## Basic Usage

### Parse and Print

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    const char* smiles = "CCO"; // Ethanol
    
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) {
        fprintf(stderr, "Failed to parse\n");
        return 1;
    }
    
    printf("Parsed: %s\n", smiles);
    printf("Atoms: %zu\n", graph->num_atoms);
    printf("Bonds: %zu\n", graph->num_edges);
    
    smiles_graph_free(graph);
    return 0;
}
```

Output:
```
Parsed: CCO
Atoms: 3
Bonds: 2
```

---

## Error Handling

### Multilingual Errors

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

void parse_with_error_handling(const char* smiles, const char* lang) {
    SmilesGraph* graph = smiles_parse(smiles);
    
    if (!graph) {
        SmilesError err = smiles_get_last_error(NULL);
        const char* msg = smiles_strerror(err, lang);
        printf("[%s] Error: %s\n", lang, msg);
        return;
    }
    
    printf("[%s] Success: %zu atoms\n", lang, graph->num_atoms);
    smiles_graph_free(graph);
}

int main() {
    const char* invalid = "C(C)(C)(C)(C)C"; // Hypervalent carbon
    
    parse_with_error_handling(invalid, "en");
    parse_with_error_handling(invalid, "pt-BR");
    parse_with_error_handling(invalid, "es");
    
    return 0;
}
```

Output:
```
[en] Error: Carbon atom exceeds maximum valence
[pt-BR] Error: Átomo de carbono excede valência máxima
[es] Error: Átomo de carbono excede valencia máxima
```

---

## Accessibility

### Screen Reader Support

```c
#include <stdio.h>
#include <stdlib.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

void describe_molecule(const char* smiles, const char* lang) {
    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) return;
    
    char* description = smiles_describe_structure(graph, lang);
    printf("[%s] %s\n", lang, description);
    
    free(description);
    smiles_graph_free(graph);
}

int main() {
    // Benzene
    describe_molecule("c1ccccc1", "en");
    describe_molecule("c1ccccc1", "pt-BR");
    describe_molecule("c1ccccc1", "es");
    
    printf("\n");
    
    // Ethanol
    describe_molecule("CCO", "en");
    describe_molecule("CCO", "pt-BR");
    describe_molecule("CCO", "es");
    
    return 0;
}
```

Output:
```
[en] Molecule with 6 atoms: 6 carbons. Contains 1 ring
[pt-BR] Molécula com 6 átomos: 6 carbonos. Contém 1 anel
[es] Molécula con 6 átomos: 6 carbonos. Contiene 1 anillo

[en] Molecule with 3 atoms: 2 carbons, 1 oxygen. Linear chain
[pt-BR] Molécula com 3 átomos: 2 carbonos, 1 oxigênio. Cadeia linear
[es] Molécula con 3 átomos: 2 carbonos, 1 oxígeno. Cadena lineal
```

---

## Batch Processing

### Process Multiple Molecules

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    const char* molecules[] = {
        "CCO",          // Ethanol
        "c1ccccc1",     // Benzene
        "CC(C)C",       // Isobutane
        "C1CCC1",       // Cyclobutane
        "C=C",          // Ethene
    };
    int num_molecules = 5;
    
    for (int i = 0; i < num_molecules; i++) {
        SmilesGraph* graph = smiles_parse(molecules[i]);
        
        if (!graph) {
            printf("Failed: %s\n", molecules[i]);
            continue;
        }
        
        printf("%s: %zu atoms, %zu bonds\n", 
               molecules[i], graph->num_atoms, graph->num_edges);
        
        smiles_graph_free(graph);
    }
    
    return 0;
}
```

Output:
```
CCO: 3 atoms, 2 bonds
c1ccccc1: 6 atoms, 6 bonds
CC(C)C: 4 atoms, 3 bonds
C1CCC1: 4 atoms, 4 bonds
C=C: 2 atoms, 1 bonds
```

---

## Graph Analysis

### Analyze Connectivity

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

void print_connectivity(const SmilesGraph* graph) {
    printf("Connectivity:\n");
    
    for (size_t i = 0; i < graph->num_atoms; i++) {
        printf("  Atom %zu:", i);
        
        // CSR iteration
        for (size_t j = graph->row_ptr[i]; j < graph->row_ptr[i+1]; j++) {
            size_t neighbor = graph->col_indices[j];
            SmilesBond bond = graph->bonds[j];
            
            char bond_char = '-';
            switch (bond.type) {
                case SMILES_BOND_SINGLE: bond_char = '-'; break;
                case SMILES_BOND_DOUBLE: bond_char = '='; break;
                case SMILES_BOND_TRIPLE: bond_char = '#'; break;
                case SMILES_BOND_AROMATIC: bond_char = ':'; break;
            }
            
            printf(" %c%zu", bond_char, neighbor);
        }
        printf("\n");
    }
}

int main() {
    SmilesGraph* graph = smiles_parse("C=CC");
    
    if (graph) {
        print_connectivity(graph);
        smiles_graph_free(graph);
    }
    
    return 0;
}
```

Output:
```
Connectivity:
  Atom 0: =1
  Atom 1: =0 -2
  Atom 2: -1
```

---

## Validation

### SMILES Validator

```c
#include <stdio.h>
#include <stdbool.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

bool validate_smiles(const char* smiles, char* error_msg, size_t error_len) {
    SmilesGraph* graph = smiles_parse(smiles);
    
    if (!graph) {
        SmilesError err = smiles_get_last_error(NULL);
        const char* msg = smiles_strerror(err, "en");
        snprintf(error_msg, error_len, "%s", msg);
        return false;
    }
    
    smiles_graph_free(graph);
    return true;
}

int main() {
    const char* test_cases[] = {
        "CCO",              // Valid
        "c1ccccc1",         // Valid
        "C(C)(C)(C)(C)C",   // Invalid: hypervalent
        "C1CC",             // Invalid: unclosed ring
        "",                 // Invalid: empty
    };
    
    for (int i = 0; i < 5; i++) {
        char error[256];
        bool valid = validate_smiles(test_cases[i], error, sizeof(error));
        
        printf("'%s': %s", test_cases[i], valid ? "VALID" : "INVALID");
        if (!valid) {
            printf(" (%s)", error);
        }
        printf("\n");
    }
    
    return 0;
}
```

Output:
```
'CCO': VALID
'c1ccccc1': VALID
'C(C)(C)(C)(C)C': INVALID (Carbon atom exceeds maximum valence)
'C1CC': INVALID (Unmatched ring closure)
'': INVALID (Empty SMILES string)
```

---

## Integration

### Command-Line Tool

```c
#include <stdio.h>
#include <stdlib.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <SMILES> [lang]\n", argv[0]);
        return 1;
    }
    
    const char* smiles = argv[1];
    const char* lang = (argc >= 3) ? argv[2] : "en";
    
    SmilesGraph* graph = smiles_parse(smiles);
    
    if (!graph) {
        SmilesError err = smiles_get_last_error(NULL);
        fprintf(stderr, "Error: %s\n", smiles_strerror(err, lang));
        return 1;
    }
    
    char* desc = smiles_describe_structure(graph, lang);
    printf("%s\n", desc);
    
    free(desc);
    smiles_graph_free(graph);
    return 0;
}
```

Usage:
```bash
$ ./smiles_tool "CCO" en
Molecule with 3 atoms: 2 carbons, 1 oxygen. Linear chain

$ ./smiles_tool "c1ccccc1" pt-BR
Molécula com 6 átomos: 6 carbonos. Contém 1 anel

$ ./smiles_tool "invalid" es
Error: Carácter inválido en entrada SMILES
```

---

## See Also

- [API Reference](../api/reference) - Complete API docs
- [Getting Started](../getting-started) - Quick start guide
- [GitHub Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples) - More examples
