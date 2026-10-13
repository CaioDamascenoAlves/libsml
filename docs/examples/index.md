# Examples

Complete programs using libsml. Each one compiles as-is with

```bash
gcc -std=c99 -Wall -Wextra -pedantic -Iinclude -o example example.c -lm
```

and the output shown is what the program prints.

## Basic Usage

### Parse and Print

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(void) {
    const char* smiles = "CCO"; /* Ethanol */

    SmilesGraph* graph = smiles_parse(smiles);
    if (!graph) {
        fprintf(stderr, "Failed to parse\n");
        return 1;
    }

    printf("Parsed: %s\n", smiles);
    printf("Atoms: %d\n", graph->num_atoms);
    printf("Bonds: %d\n", graph->num_edges / 2); /* CSR stores both directions */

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

### Localized Error Messages

`smiles_strerror()` (module `smiles_i18n.h`) returns the message for an error
code in English, Portuguese or Spanish.

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"

int main(void) {
    const SmilesError codes[] = {
        SMILES_ERR_VALENCE_EXCEEDED,
        SMILES_ERR_DUPLICATE_BOND,
        SMILES_ERR_SELF_BOND
    };
    const char* langs[] = {"en", "pt-BR", "es"};
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            printf("[%d %s] %s\n", (int)codes[i], langs[j],
                   smiles_strerror(codes[i], langs[j]));
        }
    }
    return 0;
}
```

Output:
```
[300 en] Atom exceeds maximum valence
[300 pt-BR] Átomo excede valência máxima permitida
[300 es] El átomo excede la valencia máxima permitida
[205 en] Two bonds between the same pair of atoms
[205 pt-BR] Duas ligações entre o mesmo par de átomos
[205 es] Dos enlaces entre el mismo par de átomos
[206 en] Ring closure bonds an atom to itself
[206 pt-BR] Fechamento de anel liga um átomo a si mesmo
[206 es] El cierre de anillo une un átomo consigo mismo
```

::: warning Current limitation
The parser reports failure by returning `NULL` but does not yet record which
error occurred; `smiles_get_last_error(NULL)` always returns
`SMILES_ERR_OUT_OF_MEMORY`. See [Error Handling](../api/reference#error-handling).
:::

---

## Accessibility

### Screen Reader Support

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"

static void describe_molecule(const char* smiles, const char* lang) {
    SmilesGraph* graph = smiles_parse(smiles);
    char* description;
    if (!graph) return;

    description = smiles_describe_structure(graph, lang);
    if (description) {
        printf("[%s] %s\n", lang, description);
        smiles_free_string(description);
    }
    smiles_graph_free(graph);
}

int main(void) {
    /* Benzene */
    describe_molecule("c1ccccc1", "en");
    describe_molecule("c1ccccc1", "pt-BR");
    describe_molecule("c1ccccc1", "es");

    printf("\n");

    /* Ethanol */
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

int main(void) {
    const char* molecules[] = {
        "CCO",          /* Ethanol */
        "c1ccccc1",     /* Benzene */
        "CC(C)C",       /* Isobutane */
        "C1CCC1",       /* Cyclobutane */
        "C=C"           /* Ethene */
    };
    int num_molecules = 5;
    int i;

    for (i = 0; i < num_molecules; i++) {
        SmilesGraph* graph = smiles_parse(molecules[i]);

        if (!graph) {
            printf("Failed: %s\n", molecules[i]);
            continue;
        }

        printf("%s: %d atoms, %d bonds\n",
               molecules[i], graph->num_atoms, graph->num_edges / 2);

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

static void print_connectivity(const SmilesGraph* graph) {
    int i, j;
    printf("Connectivity:\n");

    for (i = 0; i < graph->num_atoms; i++) {
        printf("  Atom %d:", i);

        /* CSR iteration */
        for (j = graph->row_ptr[i]; j < graph->row_ptr[i + 1]; j++) {
            int neighbor = graph->col_indices[j];
            char bond_char;

            switch (graph->bond_types[j]) {
                case SMILES_BOND_DOUBLE:   bond_char = '='; break;
                case SMILES_BOND_TRIPLE:   bond_char = '#'; break;
                case SMILES_BOND_AROMATIC: bond_char = ':'; break;
                default:                   bond_char = '-'; break;
            }

            printf(" %c%d", bond_char, neighbor);
        }
        printf("\n");
    }
}

int main(void) {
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

## Ring Perception

### Ring Families vs SSSR

The SSSR of bicyclo[2.2.2]octane has 2 rings, but the molecule has 3
equivalent six-membered rings. Unique Ring Families report all of them,
independently of atom order.

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(void) {
    const char* molecules[] = {
        "C1CC2CCC1CC2",       /* Bicyclo[2.2.2]octane */
        "c1ccc2ccccc2c1",     /* Naphthalene */
        "CCO"                 /* Ethanol (acyclic) */
    };
    int i, u;

    for (i = 0; i < 3; i++) {
        SmilesGraph* g = smiles_parse_ex(molecules[i], SMILES_PARSE_FULL_VALIDATION);
        if (!g) continue;

        printf("%s: SSSR %d, URFs %d\n", molecules[i], g->ring_count,
               smiles_urf_count(g));
        for (u = 0; u < smiles_urf_count(g); u++) {
            printf("  URF %d: size %d, %.0f relevant cycle(s)\n", u,
                   smiles_urf_size(g, u), smiles_urf_cycle_count(g, u));
        }
        smiles_graph_free(g);
    }
    return 0;
}
```

Output:
```
C1CC2CCC1CC2: SSSR 2, URFs 3
  URF 0: size 6, 1 relevant cycle(s)
  URF 1: size 6, 1 relevant cycle(s)
  URF 2: size 6, 1 relevant cycle(s)
c1ccc2ccccc2c1: SSSR 2, URFs 2
  URF 0: size 6, 1 relevant cycle(s)
  URF 1: size 6, 1 relevant cycle(s)
CCO: SSSR 0, URFs 0
```

See [Ring Perception](../api/reference#ring-perception) for the full API,
including cycle enumeration and smallest-ring queries.

---

## Validation

### SMILES Validator

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(void) {
    const char* test_cases[] = {
        "CCO",              /* Valid */
        "c1ccccc1",         /* Valid */
        "C(C)(C)(C)(C)C",   /* Invalid: pentavalent carbon */
        "C1CC",             /* Invalid: unclosed ring */
        "C11",              /* Invalid: self-bond */
        "C1C1",             /* Invalid: duplicate bond */
        ""                  /* Invalid: empty */
    };
    int i;

    for (i = 0; i < 7; i++) {
        printf("'%s': %s\n", test_cases[i],
               smiles_validate(test_cases[i]) ? "VALID" : "INVALID");
    }

    return 0;
}
```

Output:
```
'CCO': VALID
'c1ccccc1': VALID
'C(C)(C)(C)(C)C': INVALID
'C1CC': INVALID
'C11': INVALID
'C1C1': INVALID
'': INVALID
```

---

## Integration

### Command-Line Tool

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"

int main(int argc, char** argv) {
    const char* smiles;
    const char* lang;
    SmilesGraph* graph;
    char* desc;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <SMILES> [lang]\n", argv[0]);
        return 1;
    }

    smiles = argv[1];
    lang = (argc >= 3) ? argv[2] : "en";

    graph = smiles_parse(smiles);
    if (!graph) {
        fprintf(stderr, "Error: invalid SMILES '%s'\n", smiles);
        return 1;
    }

    desc = smiles_describe_structure(graph, lang);
    if (desc) {
        printf("%s\n", desc);
        smiles_free_string(desc);
    }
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

$ ./smiles_tool "CC(C)C" es
Molécula con 4 átomos: 4 carbonos. Cadena ramificada con 1 punto de ramificación

$ ./smiles_tool "C1CC" en
Error: invalid SMILES 'C1CC'
```

---

## See Also

- [API Reference](../api/reference) - Complete API docs
- [Molecular Properties API](../api/properties) - Descriptor examples
- [Getting Started](../getting-started) - Quick start guide
- [GitHub Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples) - More examples
