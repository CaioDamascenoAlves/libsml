# Getting Started

## Installation

libsml is a header-only library (stb style). Copy `include/smiles.h` into your
project and, in **exactly one** source file, define the implementation macro
before including it:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

`smiles.h` alone parses SMILES into CSR graphs and performs valence validation,
ring perception and aromaticity detection. Three opt-in modules add more; each
includes `smiles.h` itself and has its own implementation macro:

| Header | Implementation macro | Provides |
|--------|----------------------|----------|
| `smiles_properties.h` | `SMILES_PROPERTIES_IMPLEMENTATION` | LogP, TPSA, molecular weight, H-bond counts, Lipinski |
| `smiles_algorithms.h` | `SMILES_ALGORITHMS_IMPLEMENTATION` | Graph algorithms (centrality, communities, shortest paths, substructure search) |
| `smiles_i18n.h` | `SMILES_I18N_IMPLEMENTATION` | Error messages in English, Portuguese and Spanish; structure descriptions |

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

int main(void) {
    /* Parse a simple molecule (ethanol) */
    SmilesGraph* graph = smiles_parse("CCO");

    if (graph == NULL) {
        fprintf(stderr, "Failed to parse SMILES\n");
        return 1;
    }

    printf("Parsed molecule with %d atoms\n", smiles_atom_count(graph));
    /* The CSR stores each bond in both directions */
    printf("Number of bonds: %d\n", smiles_bond_count(graph) / 2);

    smiles_graph_free(graph);
    return 0;
}
```

### Compile and Run

```bash
gcc -std=c99 -O2 -Iinclude -o example example.c -lm
./example
```

Output:
```
Parsed molecule with 3 atoms
Number of bonds: 2
```

## Error Handling

`smiles_parse()` returns `NULL` for any invalid input (syntax error, valence
violation, self-bond such as `C11`, duplicate bond such as `C1C1`, unclosed ring
closure such as `C1CC`) and on allocation failure:

```c
SmilesGraph* graph = smiles_parse("C(C)(C)(C)(C)C"); /* Invalid: pentavalent carbon */

if (graph == NULL) {
    printf("Invalid SMILES\n");
}
```

::: warning Current limitation
The specific cause of a parse failure is not yet reported:
`smiles_get_last_error(NULL)` always returns `SMILES_ERR_OUT_OF_MEMORY`. Treat a
`NULL` result as "invalid or unparseable input".
:::

The `smiles_i18n.h` module translates any `SmilesError` code into English,
Portuguese or Spanish:

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"

int main(void) {
    SmilesError error = SMILES_ERR_UNCLOSED_RING;

    printf("EN: %s\n", smiles_strerror(error, "en"));
    printf("PT: %s\n", smiles_strerror(error, "pt-BR"));
    printf("ES: %s\n", smiles_strerror(error, "es"));
    return 0;
}
```

Output:
```
EN: Ring closure marker without matching pair
PT: Marcador de fechamento de anel sem par correspondente
ES: Marcador de cierre de anillo sin par correspondiente
```

## Common Use Cases

### 1. Molecule Validation

```c
bool valid = smiles_validate("c1ccccc1");   /* true */
bool invalid = smiles_validate("C1CC");     /* false: unclosed ring */
```

### 2. Atom Counting

```c
void count_atoms(const char* smiles) {
    SmilesGraph* graph = smiles_parse(smiles);
    int i;
    if (!graph) return;

    for (i = 0; i < graph->num_atoms; i++) {
        printf("Atom %d: type=%d\n", i, (int)graph->atoms[i].type);
    }

    smiles_graph_free(graph);
}
```

### 3. Graph Analysis

```c
void analyze_graph(const char* smiles) {
    SmilesGraph* graph = smiles_parse(smiles);
    int i;
    if (!graph) return;

    printf("Atoms: %d\n", graph->num_atoms);
    printf("Bonds: %d\n", graph->num_edges / 2);

    /* Access the CSR representation */
    for (i = 0; i < graph->num_atoms; i++) {
        int degree = graph->row_ptr[i + 1] - graph->row_ptr[i];
        printf("Atom %d has degree %d\n", i, degree);
    }

    smiles_graph_free(graph);
}
```

### 4. Rings and Aromaticity

`smiles_parse()` does not perceive rings. Request them with `smiles_parse_ex()`:

```c
SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_FULL_VALIDATION);
if (g) {
    printf("SSSR rings: %d\n", g->ring_count);                 /* 2 */
    printf("Ring families: %d\n", smiles_urf_count(g));       /* 2 */
    printf("Smallest ring at atom 0: %d\n",
           smiles_atom_smallest_ring(g, 0));                   /* 6 */
    smiles_graph_free(g);
}
```

Ring perception computes a minimum cycle basis (SSSR), the relevant cycles and
the Unique Ring Families; see [Ring Perception](/api/reference#ring-perception).

## Performance Tips

### 1. Choose the Validation Level

Each level adds work. Single-thread throughput on ChEMBL (2.85M molecules,
AMD Ryzen 5 5500U, [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):

| Call | Level | 1 thread |
|------|-------|----------|
| `smiles_parse_ex(s, SMILES_PARSE_SYNTAX_ONLY)` | `0x00` | 0.83M mol/s |
| `smiles_parse(s)` | `0x01` (valence) | 0.63M mol/s |
| `smiles_parse_ex(s, SMILES_PARSE_FULL_VALIDATION)` † | `0x07` | 0.42M mol/s |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

### 2. Batch Parsing with an Arena

`smiles_parse_into()` places each graph in a caller-owned arena, so a batch
needs one allocation instead of one per molecule:

```c
const char* molecules[] = {"CCO", "c1ccccc1", "CC(C)C"};
SmilesArena arena;
int i;

smiles_arena_init(&arena, 1 << 20); /* 1 MiB */
for (i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse_into(molecules[i], &arena,
                                       SMILES_PARSE_VALIDATE_VALENCE);
    if (g) {
        /* Process... */
    }
    smiles_arena_reset(&arena);
}
smiles_arena_destroy(&arena);
```

If you enable `SMILES_PARSE_DETECT_RINGS`, call `smiles_graph_free(g)` before
`smiles_arena_reset()`: ring data is always heap-allocated.

### 3. Memory Management

Always free graphs returned by `smiles_parse()` and `smiles_parse_ex()`:

```c
SmilesGraph* graph = smiles_parse("CCO");
/* ... use graph ... */
smiles_graph_free(graph);
```

### 4. Compilation Flags

For maximum performance:

```bash
gcc -std=c99 -O3 -march=native -flto -Iinclude -o fast example.c -lm
```

## Next Steps

- Read the [API Reference](/api/reference)
- Read the [Architecture](/architecture/design) guide
- Explore [Accessibility Features](/guide/accessibility)
- See the [Examples](/examples/)
- Review the [Benchmarks](/benchmarks/performance)

## Support

- GitHub Issues: [Report a bug](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentation: [libsml site](https://caiodamascenoalves.github.io/libsml/)
- License: MIT
