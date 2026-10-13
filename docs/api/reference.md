# API Reference

API documentation for the libsml core header `smiles.h` and the
internationalization module `smiles_i18n.h`. Molecular descriptors
(`smiles_properties.h`) are documented in [Molecular Properties API](./properties);
network-science algorithms (`smiles_algorithms.h`) in the
[Graph Algorithms guide](../guide/graph-algorithms).

All signatures below are copied from the headers. Indices (atoms, URFs, CSR
slots) are `int` and zero-based.

## Core Functions

### smiles_parse()

Parse a SMILES string into a CSR molecular graph, with valence validation and
without ring perception or aromaticity detection.

```c
SmilesGraph* smiles_parse(const char* smiles_string);
```

**Parameters:**
- `smiles_string` - Null-terminated SMILES string

**Returns:**
- Pointer to `SmilesGraph` on success (free with `smiles_graph_free()`)
- `NULL` on any failure: `NULL` or empty input, lexical or syntactic error,
  valence violation, or allocation failure

Equivalent to `smiles_parse_ex(smiles_string, SMILES_PARSE_VALIDATE_VALENCE)`.
Ring data (`ring_count`, `ring_info`) is not computed; use `smiles_parse_ex()`
with `SMILES_PARSE_DETECT_RINGS` or call `smiles_detect_rings()` afterwards.

The parser rejects self-bonds (`C11`), duplicate bonds between the same atom
pair (`C1C1`, `C12CC12`) and unclosed ring closures (`C1CC`).

**Example:**
```c
SmilesGraph* graph = smiles_parse("CCO");
if (graph == NULL) {
    fprintf(stderr, "Parse failed\n");
    return 1;
}
/* Use graph... */
smiles_graph_free(graph);
```

---

### smiles_parse_ex()

Parse with an explicit validation level.

```c
SmilesGraph* smiles_parse_ex(const char* smiles_string, SmilesParseFlags flags);
```

**Parameters:**
- `smiles_string` - Null-terminated SMILES string
- `flags` - Bitwise OR of `SmilesParseFlags`:

| Flag | Value | Effect |
|------|-------|--------|
| `SMILES_PARSE_SYNTAX_ONLY` | `0x00` | Build the CSR graph only |
| `SMILES_PARSE_VALIDATE_VALENCE` | `0x01` | Reject atoms exceeding their valence (default of `smiles_parse()`) |
| `SMILES_PARSE_DETECT_RINGS` | `0x02` | Run `smiles_detect_rings()` |
| `SMILES_PARSE_DETECT_AROMATICITY` | `0x04` | Run `smiles_detect_aromaticity()` |
| `SMILES_PARSE_FULL_VALIDATION` | `0x07` | All of the above |

**Returns:**
- Pointer to `SmilesGraph` on success, `NULL` on failure (including a failed
  ring or aromaticity step)

**Example:**
```c
SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_FULL_VALIDATION);
```

---

### smiles_parse_into()

Parse into a caller-provided memory arena (batch processing without per-molecule
`malloc` for the graph itself).

```c
SmilesGraph* smiles_parse_into(const char* smiles_string, SmilesArena* arena,
                               SmilesParseFlags flags);
```

**Returns:**
- Graph allocated inside `arena`, or `NULL` on failure (including arena exhaustion)

**Note:** ring perception data is always heap-allocated, even for arena graphs.
If rings were detected, call `smiles_graph_free()` on the graph before
`smiles_arena_reset()`; it releases the ring data and leaves the arena block alone.

Arena functions:

```c
void  smiles_arena_init(SmilesArena* arena, size_t size);
void  smiles_arena_reset(SmilesArena* arena);
void  smiles_arena_destroy(SmilesArena* arena);
void* smiles_arena_alloc(SmilesArena* arena, size_t size);
void* smiles_arena_alloc_align(SmilesArena* arena, size_t size, size_t alignment);
```

---

### smiles_graph_free()

Free a graph and its ring perception data.

```c
void smiles_graph_free(SmilesGraph* graph);
```

**Parameters:**
- `graph` - Graph to free (may be `NULL`)

**Example:**
```c
SmilesGraph* graph = smiles_parse("c1ccccc1");
/* ... use graph ... */
smiles_graph_free(graph);
```

---

### smiles_validate()

Check whether a string parses under the default level of `smiles_parse()`.

```c
bool smiles_validate(const char* smiles_string);
```

**Returns:**
- `true` if `smiles_parse()` succeeds and yields at least one atom, `false` otherwise

---

### smiles_atom_count() / smiles_bond_count()

```c
int smiles_atom_count(const SmilesGraph* graph);
int smiles_bond_count(const SmilesGraph* graph);
```

**Returns:**
- `smiles_atom_count()`: `graph->num_atoms`, or `0` for `NULL`
- `smiles_bond_count()`: `graph->num_edges`, or `0` for `NULL`. This is the
  number of **directed CSR entries**, i.e. twice the number of bonds
  (`CCO` gives 4).

---

### smiles_print_graph()

Print a textual dump of the graph to `stdout` (debugging aid).

```c
void smiles_print_graph(const SmilesGraph* graph);
```

---

## Ring Perception

`smiles_detect_rings()` computes a true minimum cycle basis (SSSR), the
Relevant Cycles and the Unique Ring Families (URFs) of the graph, following
Vismara's relevant cycle families and the URF definition of Kolodzik, Urbaczek
and Rarey (2012), as in RingDecomposerLib. The result is canonical and
independent of atom order (URFs, relevant cycles and smallest-ring sizes; the
particular SSSR chosen is deterministic and order-independent except among atoms
that Weisfeiler-Lehman refinement cannot separate). There is no limit on ring
size and the implementation is iterative (no recursion). It was validated with
0 divergences against RingDecomposerLib on 2,854,815 ChEMBL 36 molecules.

Why URFs: the SSSR is not unique. Bicyclo[2.2.2]octane (`C1CC2CCC1CC2`) has
an SSSR of 2 rings but 3 equivalent six-membered rings; libsml reports
`ring_count == 2` and `smiles_urf_count() == 3`. Use URFs, not the SSSR, for
order-invariant ring features.

### smiles_detect_rings()

```c
bool smiles_detect_rings(SmilesGraph* graph);
```

**Parameters:**
- `graph` - Parsed molecular graph (modified in place)

**Returns:**
- `true` on success; for an acyclic graph `ring_count == 0` and `ring_info == NULL`
- `false` for `NULL`, an empty graph, a non-simple graph or allocation failure
  (no ring data is kept)

Fills `graph->ring_count`, `graph->ring_sizes`, `graph->ring_atoms` (the SSSR;
each ring is an ordered cycle of bonded atoms) and `graph->ring_info`.
Idempotent for an unchanged graph.

**Complexity:** O(V + E) for acyclic graphs; ring systems with cyclomatic
number >= 2 add Weisfeiler-Lehman refinement and the relevant cycle family
computation (see the Doxygen comment in `smiles.h` for the full bound).

---

### smiles_detect_aromaticity()

Hückel (4n+2) aromaticity perception.

```c
bool smiles_detect_aromaticity(SmilesGraph* graph);
```

**Parameters:**
- `graph` - Graph whose rings were detected by `smiles_detect_rings()`

**Returns:**
- `true` on success, `false` on error

Candidate rings are the relevant cycles of sizes 3 to 8
(`SMILES_AROMATIC_MAX_RING`) of every URF, a unique set unlike one particular
SSSR. A candidate needs at least one aromatic bond, and every atom not written
as aromatic must be sp2-capable in it (a carbon needs a double bond in the cycle
or an exocyclic double bond; a heteroatom fewer than 4 neighbours). Aromaticity
written in the input is never removed, only extended. Metals are not handled.

At most `SMILES_AROMATIC_CYCLE_CAP` cycles (default 1000, overridable with a
`#define` before the implementation) are tested per URF; if a URF has more, the
result is approximate and `smiles_aromaticity_is_approximate()` returns `true`.

Results are stored in `atoms[i].is_aromatic` (`SmilesAromaticity`).

---

### smiles_urf_count()

```c
int smiles_urf_count(const SmilesGraph* graph);
```

**Returns:** number of Unique Ring Families; `0` for `NULL`, an acyclic graph,
or a graph whose rings were not detected. O(1).

---

### smiles_urf_size()

```c
int smiles_urf_size(const SmilesGraph* graph, int urf);
```

**Parameters:**
- `urf` - URF index in `[0, smiles_urf_count(graph))`

**Returns:** ring size shared by every relevant cycle of the URF, or `-1` for
invalid input. O(1).

---

### smiles_urf_atoms()

```c
int smiles_urf_atoms(const SmilesGraph* graph, int urf, const int** atoms);
```

**Parameters:**
- `urf` - URF index
- `atoms` - Receives a pointer to the ascending atom list (owned by the graph;
  do not free); may be `NULL`

**Returns:** number of atoms covered by the URF (union of its relevant cycles),
or `-1` for invalid input (then `*atoms = NULL`). O(1).

---

### smiles_urf_bonds()

```c
int smiles_urf_bonds(const SmilesGraph* graph, int urf, const int** edges);
```

**Parameters:**
- `urf` - URF index
- `edges` - Receives a pointer to the ascending list of CSR slots (direction
  `u < v`) of the bonds covered by the URF (owned by the graph); may be `NULL`

**Returns:** number of bonds, or `-1` for invalid input (then `*edges = NULL`). O(1).

A slot `s` identifies the bond `u -> col_indices[s]`, where `u` is the atom with
`row_ptr[u] <= s < row_ptr[u + 1]`; its type is `bond_types[s]`.

---

### smiles_urf_cycle_count()

```c
double smiles_urf_cycle_count(const SmilesGraph* graph, int urf);
```

**Returns:** number of relevant cycles in the URF (exact up to 2^53, rounded
above that, `INFINITY` on overflow), or `-1.0` for invalid input. O(1).

---

### smiles_atom_urfs()

```c
int smiles_atom_urfs(const SmilesGraph* graph, int atom, const int** urfs);
```

**Parameters:**
- `atom` - Atom index
- `urfs` - Receives a pointer to the ascending list of URF ids containing the
  atom (owned by the graph); may be `NULL`

**Returns:** number of URFs (`0` if the atom is acyclic), or `-1` for invalid
input. O(1).

---

### smiles_atom_smallest_ring()

```c
int smiles_atom_smallest_ring(const SmilesGraph* graph, int atom);
```

**Returns:** size of the smallest ring through the atom (exact, atom-order
invariant), `0` if the atom is in no ring, `-1` for invalid input. O(1).

---

### smiles_bond_smallest_ring()

```c
int smiles_bond_smallest_ring(const SmilesGraph* graph, int u, int v);
```

**Returns:** size of the smallest ring through the bond `u-v`, `0` for a
non-ring bond, `-1` if `u` and `v` are not bonded or the input is invalid.
O(deg(u)).

---

### smiles_aromaticity_is_approximate()

```c
bool smiles_aromaticity_is_approximate(const SmilesGraph* graph);
```

**Returns:** `true` if some URF had more relevant cycles than
`SMILES_AROMATIC_CYCLE_CAP` during `smiles_detect_aromaticity()`. O(1).

---

### smiles_urf_enumerate_cycles()

Enumerate the relevant cycles of a URF as ordered atom lists.

```c
typedef bool (*SmilesCycleCallback)(const int* atoms, int size, void* ctx);

int smiles_urf_enumerate_cycles(const SmilesGraph* graph, int urf, int max_cycles,
                                SmilesCycleCallback callback, void* ctx);
```

**Parameters:**
- `urf` - URF index
- `max_cycles` - Maximum number of cycles to deliver (`>= 0`)
- `callback` - Called once per cycle with `size` consecutive bonded atoms;
  return `false` to stop. The `atoms` buffer is only valid during the call.
- `ctx` - User pointer passed to `callback`

**Returns:**
- Number of cycles delivered
- `-1` if `max_cycles` was reached before the URF was exhausted, or the callback
  stopped early
- `-2` on invalid input or allocation failure

**Complexity:** O(cycles x ring size + V_s + E_s) time and O(V_s + E_s) memory
per family (V_s/E_s = ring system size), independent of `max_cycles`.

---

### Example: ring families of naphthalene

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

static bool print_cycle(const int* atoms, int size, void* ctx) {
    int i;
    (void)ctx;
    printf("    cycle:");
    for (i = 0; i < size; i++) printf(" %d", atoms[i]);
    printf("\n");
    return true; /* keep going */
}

int main(void) {
    /* Naphthalene */
    SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_FULL_VALIDATION);
    int u, n;
    if (!g) return 1;

    printf("SSSR rings: %d\n", g->ring_count);
    printf("URFs: %d\n", smiles_urf_count(g));
    for (u = 0; u < smiles_urf_count(g); u++) {
        const int* atoms = NULL;
        n = smiles_urf_atoms(g, u, &atoms);
        printf("  URF %d: size %d, %d atoms, %.0f relevant cycle(s)\n",
               u, smiles_urf_size(g, u), n, smiles_urf_cycle_count(g, u));
        smiles_urf_enumerate_cycles(g, u, 10, print_cycle, NULL);
    }
    printf("Smallest ring through atom 3: %d\n", smiles_atom_smallest_ring(g, 3));
    printf("Smallest ring through bond 3-8: %d\n", smiles_bond_smallest_ring(g, 3, 8));
    printf("Aromaticity approximate: %s\n",
           smiles_aromaticity_is_approximate(g) ? "yes" : "no");

    smiles_graph_free(g);
    return 0;
}
```

Output:
```
SSSR rings: 2
URFs: 2
  URF 0: size 6, 6 atoms, 1 relevant cycle(s)
    cycle: 8 9 0 1 2 3
  URF 1: size 6, 6 atoms, 1 relevant cycle(s)
    cycle: 8 7 6 5 4 3
Smallest ring through atom 3: 6
Smallest ring through bond 3-8: 6
Aromaticity approximate: no
```

---

## Stereochemistry and Valence

### smiles_assign_cip_chirality() / smiles_get_cip_chirality()

```c
bool smiles_assign_cip_chirality(SmilesGraph* graph);
SmilesCIPChirality smiles_get_cip_chirality(const SmilesGraph* graph, int atom_index);
```

`smiles_assign_cip_chirality()` assigns Cahn-Ingold-Prelog descriptors to the
stereocenters written with `@`/`@@` and stores them in `atoms[i].cip_chirality`;
`smiles_get_cip_chirality()` reads one back (`SMILES_CIP_NONE` if unassigned).

### smiles_validate_valence()

```c
bool smiles_validate_valence(const SmilesGraph* graph);
```

**Returns:** `true` if every atom respects its allowed valence (the check that
`SMILES_PARSE_VALIDATE_VALENCE` applies during parsing).

---

## Error Handling

### smiles_get_last_error()

```c
SmilesError smiles_get_last_error(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Graph instance (may be `NULL`)

**Returns:**
- `graph->last_error` for a non-`NULL` graph (`SMILES_SUCCESS` for every graph
  returned by the parser)
- `SMILES_ERR_OUT_OF_MEMORY` when `graph` is `NULL`

::: warning Current limitation
The parse functions report failure only by returning `NULL`; the specific cause
(for example `SMILES_ERR_UNCLOSED_RING` or `SMILES_ERR_SELF_BOND`) is not
recorded anywhere the caller can read. `smiles_get_last_error(NULL)` therefore
always returns `SMILES_ERR_OUT_OF_MEMORY`, whatever the real cause was. Treat a
`NULL` result as "invalid or unparseable input".
:::

---

### smiles_strerror()

Get a human-readable message for an error code. Requires `smiles_i18n.h`:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
```

```c
const char* smiles_strerror(SmilesError error, const char* lang);
```

**Parameters:**
- `error` - A `SmilesError` value
- `lang` - `"en"`, `"pt-BR"` (or `"pt"`), `"es"` (or `"es-ES"`); `NULL` or any
  other value selects English

**Returns:**
- Pointer to a static string (do not free); `"Unknown error"` for codes outside
  `[0, 500)`

**Example:**
```c
SmilesError err = SMILES_ERR_SELF_BOND;

printf("EN: %s\n", smiles_strerror(err, "en"));
printf("PT: %s\n", smiles_strerror(err, "pt-BR"));
printf("ES: %s\n", smiles_strerror(err, "es"));
```

Output:
```
EN: Ring closure bonds an atom to itself
PT: Fechamento de anel liga um átomo a si mesmo
ES: El cierre de anillo une un átomo consigo mismo
```

---

## Accessibility

### smiles_describe_structure()

Generate a plain-language description of a molecule for screen readers.
Requires `smiles_i18n.h` (see above).

```c
char* smiles_describe_structure(const SmilesGraph* graph, const char* lang);
```

**Parameters:**
- `graph` - Graph to describe
- `lang` - `"en"`, `"pt-BR"` (or `"pt"`), `"es"` (or `"es-ES"`); `NULL` or any
  other value selects English

**Returns:**
- Heap-allocated string; release it with `smiles_free_string()` (or `free()`)
- `NULL` if `graph` is `NULL` or allocation fails

The description lists the atom count, the counts of C, O, N, S and P, and either
the number of rings (cyclomatic number E - V + 1), the number of branch points,
or "linear chain".

**Example:**
```c
SmilesGraph* benzene = smiles_parse("c1ccccc1");

char* desc_en = smiles_describe_structure(benzene, "en");
printf("%s\n", desc_en);
/* Molecule with 6 atoms: 6 carbons. Contains 1 ring */

char* desc_pt = smiles_describe_structure(benzene, "pt-BR");
printf("%s\n", desc_pt);
/* Molécula com 6 átomos: 6 carbonos. Contém 1 anel */

smiles_free_string(desc_en);
smiles_free_string(desc_pt);
smiles_graph_free(benzene);
```

---

## Data Structures

### SmilesGraph

Main graph structure representing a parsed molecule.

```c
typedef struct SmilesGraph {
    SmilesAtom* atoms;
    int num_atoms;

    /* CSR (Compressed Sparse Row) format */
    int* row_ptr;                    /* size: num_atoms + 1 */
    int* col_indices;                /* size: num_edges */
    SmilesBondType* bond_types;      /* size: num_edges */
    SmilesBondStereo* bond_stereos;  /* size: num_edges */
    int num_edges;                   /* directed entries = 2 x bonds */

    /* Ring perception: SSSR (filled by smiles_detect_rings) */
    int ring_count;
    int* ring_sizes;
    int** ring_atoms;                /* each ring an ordered cycle */
    void* ring_pool;                 /* internal */

    /* Error tracking */
    SmilesError last_error;
    size_t error_position;

    bool is_arena_alloc;             /* allocated by smiles_parse_into */

    /* Ring families and ring membership (NULL = no rings or not computed) */
    SmilesRingInfo* ring_info;
} SmilesGraph;
```

Every bond `u-v` appears twice in the CSR arrays (`u -> v` and `v -> u`).

**CSR Access Example:**
```c
/* Iterate over neighbours of atom i */
int j;
for (j = graph->row_ptr[i]; j < graph->row_ptr[i + 1]; j++) {
    int neighbor = graph->col_indices[j];
    SmilesBondType type = graph->bond_types[j];
    printf("Atom %d connects to %d with bond type %d\n", i, neighbor, (int)type);
}
```

---

### SmilesRingInfo

Ring perception results beyond the SSSR, stored in `graph->ring_info` by
`smiles_detect_rings()` (`NULL` for acyclic graphs or when rings were not
detected). The layout is internal and may change between versions: read it
through the `smiles_urf_*`, `smiles_atom_urfs()` and `smiles_*_smallest_ring()`
accessors above, not by accessing fields directly.

---

### SmilesAtom

```c
typedef struct {
    SmilesAtomType type;
    int charge;                       /* formal charge */
    int hydrogen_count;               /* explicit H from bracket atoms */
    SmilesStereo stereochemistry;     /* @ / @@ */
    uint8_t isotope;                  /* 0 = natural abundance; 13 for [13C] */
    SmilesAromaticity is_aromatic;    /* set by parser and smiles_detect_aromaticity */
    SmilesCIPChirality cip_chirality; /* set by smiles_assign_cip_chirality */
} SmilesAtom;
```

---

## Enums

### SmilesError

```c
typedef enum {
    SMILES_SUCCESS = 0,

    /* Lexical errors (100-199) */
    SMILES_ERR_INVALID_CHARACTER = 100,
    SMILES_ERR_UNEXPECTED_EOF = 101,
    SMILES_ERR_INVALID_BRACKET_ATOM = 102,
    SMILES_ERR_INVALID_RING_NUMBER = 103,

    /* Syntactic errors (200-299) */
    SMILES_ERR_UNBALANCED_PARENTHESES = 200,
    SMILES_ERR_UNCLOSED_RING = 201,
    SMILES_ERR_DUPLICATE_RING_NUMBER = 202,
    SMILES_ERR_INVALID_BOND_SYNTAX = 203,
    SMILES_ERR_EMPTY_INPUT = 204,
    SMILES_ERR_DUPLICATE_BOND = 205,   /* two bonds between the same atom pair */
    SMILES_ERR_SELF_BOND = 206,        /* ring closure bonds an atom to itself */

    /* Semantic/Chemical errors (300-399) */
    SMILES_ERR_VALENCE_EXCEEDED = 300,
    SMILES_ERR_INVALID_STEREOCHEMISTRY = 301,
    SMILES_ERR_INVALID_AROMATICITY = 302,

    /* Memory/Resource errors (400-499) */
    SMILES_ERR_OUT_OF_MEMORY = 400,
    SMILES_ERR_STACK_OVERFLOW = 401
} SmilesError;
```

All codes have messages in English, Portuguese and Spanish via `smiles_strerror()`.

---

### SmilesAtomType

```c
typedef enum {
    SMILES_ATOM_C,
    SMILES_ATOM_N,
    SMILES_ATOM_O,
    SMILES_ATOM_S,
    SMILES_ATOM_P,
    SMILES_ATOM_F,
    SMILES_ATOM_Cl,
    SMILES_ATOM_Br,
    SMILES_ATOM_I,
    /* ... Si, As, Se, B, metals and other elements (see smiles.h) ... */
    SMILES_ATOM_UNKNOWN   /* last value */
} SmilesAtomType;
```

---

### SmilesBondType

```c
typedef enum {
    SMILES_BOND_UNDEFINED = 0,
    SMILES_BOND_SINGLE = 1,
    SMILES_BOND_DOUBLE = 2,
    SMILES_BOND_TRIPLE = 3,
    SMILES_BOND_AROMATIC = 4,
    SMILES_BOND_UP = 5,     /* / */
    SMILES_BOND_DOWN = 6    /* \ */
} SmilesBondType;
```

---

### SmilesStereo, SmilesBondStereo, SmilesCIPChirality

```c
typedef enum {
    SMILES_STEREO_NONE,
    SMILES_STEREO_TETRA_CW,     /* @ as parsed */
    SMILES_STEREO_TETRA_CCW     /* @@ as parsed */
} SmilesStereo;

typedef enum {
    SMILES_BOND_STEREO_NONE = 0,
    SMILES_BOND_STEREO_UP   = 1,  /* / */
    SMILES_BOND_STEREO_DOWN = 2,  /* \ */
    SMILES_BOND_STEREO_CIS  = 3,  /* Z, calculated */
    SMILES_BOND_STEREO_TRANS = 4  /* E, calculated */
} SmilesBondStereo;

typedef enum {
    SMILES_CIP_NONE, SMILES_CIP_R, SMILES_CIP_S, SMILES_CIP_E, SMILES_CIP_Z
} SmilesCIPChirality;
```

---

### SmilesAromaticity

```c
typedef enum {
    SMILES_AROMATIC_NONE = 0,     /* not aromatic or not determined */
    SMILES_AROMATIC_TRUE = 1,     /* aromatic */
    SMILES_AROMATIC_UNKNOWN = 2   /* detection failed or inconclusive */
} SmilesAromaticity;
```

---

## Configuration Macros

### Version

```c
#define SMILES_VERSION_MAJOR 0
#define SMILES_VERSION_MINOR 1
#define SMILES_VERSION_PATCH 0
#define SMILES_VERSION_STRING "0.1.0"
```

Semantic Versioning 2.0.0; available without `SMILES_IMPLEMENTATION`.

### Allocator hooks

Ring perception allocates through four stb-style macros. To use a custom
allocator, define **all four** before including the implementation:

```c
#define SMILES_MALLOC(sz)      my_malloc(sz)
#define SMILES_CALLOC(n, sz)   my_calloc((n), (sz))
#define SMILES_REALLOC(p, sz)  my_realloc((p), (sz))
#define SMILES_FREE(p)         my_free(p)
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

The defaults are `malloc`, `calloc`, `realloc` and `free`. The hooks cover the
ring perception and aromaticity data (`ring_sizes`, `ring_atoms`, `ring_info`
and their temporaries); the graph block itself is allocated with the standard
library allocator.

### Aromaticity limits

- `SMILES_AROMATIC_CYCLE_CAP` (default `1000`): maximum relevant cycles tested
  per URF by `smiles_detect_aromaticity()`; may be defined before the
  implementation.
- `SMILES_AROMATIC_MAX_RING` (`8`): largest ring size considered aromatic.

---

## Memory Management

### Best Practices

1. **Always free graphs:**
```c
SmilesGraph* g = smiles_parse("CCO");
/* ... use g ... */
smiles_graph_free(g);
```

2. **Check for NULL:**
```c
SmilesGraph* g = smiles_parse(input);
if (!g) {
    /* Invalid input or allocation failure */
    return;
}
```

3. **Free descriptions:**
```c
char* desc = smiles_describe_structure(g, "en");
printf("%s\n", desc);
smiles_free_string(desc);
```

4. **Do not free pointers returned by the ring accessors**
   (`smiles_urf_atoms()`, `smiles_urf_bonds()`, `smiles_atom_urfs()`): they are
   owned by the graph and released by `smiles_graph_free()`.

### Memory Validation

The test suite runs under AddressSanitizer/UBSan (`make test`) and Valgrind
(`make memcheck`). To check your own program:

```bash
gcc -std=c99 -g -Iinclude -o test test.c -lm
valgrind --leak-check=full ./test
```

---

## Thread Safety

The parser keeps no global mutable state: `smiles_parse()`, `smiles_parse_ex()`
and the read-only accessors can be called concurrently from several threads on
different inputs (the multi-thread benchmarks do exactly this). Functions that
modify a graph (`smiles_detect_rings()`, `smiles_detect_aromaticity()`,
`smiles_assign_cip_chirality()`) must not run concurrently on the same graph,
and a `SmilesArena` must not be shared between threads without external locking.

---

## Performance Notes

1. **Zero-copy tokenizer**: the input string is not modified or copied
2. **Static error messages**: `smiles_strerror()` allocates nothing
3. **CSR representation**: cache-friendly neighbour iteration
4. **Opt-in ring perception**: `smiles_parse()` skips rings and aromaticity;
   request them with `smiles_parse_ex()` flags only when needed

Measured throughput is listed in [Performance](../benchmarks/performance) and in
[`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md).

---

## See Also

- [Getting Started](../getting-started) - Quick start guide
- [Molecular Properties API](./properties) - LogP, TPSA, MW, Lipinski
- [Examples](../examples/) - Code samples
- [Architecture](../architecture/design) - Internal design
