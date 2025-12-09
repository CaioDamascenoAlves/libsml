# API Reference

Complete API documentation for libsml.

## Core Functions

### smiles_parse()

Parse a SMILES string into a graph representation.

```c
SmilesGraph* smiles_parse(const char* smiles);
```

**Parameters:**
- `smiles` - Null-terminated SMILES string

**Returns:**
- Pointer to `SmilesGraph` on success
- `NULL` on parsing error (check error with `smiles_get_last_error()`)

**Example:**
```c
SmilesGraph* graph = smiles_parse("CCO");
if (graph == NULL) {
    fprintf(stderr, "Parse failed\n");
    return 1;
}
// Use graph...
smiles_graph_free(graph);
```

---

### smiles_graph_free()

Free memory allocated for a graph.

```c
void smiles_graph_free(SmilesGraph* graph);
```

**Parameters:**
- `graph` - Graph to free (can be NULL)

**Example:**
```c
SmilesGraph* graph = smiles_parse("c1ccccc1");
// ... use graph ...
smiles_graph_free(graph); // Always free!
```

---

## Error Handling

### smiles_get_last_error()

Get the last error that occurred during parsing.

```c
SmilesError smiles_get_last_error(const SmilesGraph* graph);
```

**Parameters:**
- `graph` - Graph instance (can be NULL to get global error)

**Returns:**
- `SmilesError` enum value

**Example:**
```c
SmilesGraph* graph = smiles_parse("invalid");
if (!graph) {
    SmilesError err = smiles_get_last_error(NULL);
    printf("Error code: %d\n", err);
}
```

---

### smiles_strerror()

Get human-readable error message in specified language.

```c
const char* smiles_strerror(SmilesError error, const char* lang);
```

**Parameters:**
- `error` - Error code from `smiles_get_last_error()`
- `lang` - Language code: `"en"`, `"pt-BR"`, or `"es"` (NULL defaults to English)

**Returns:**
- Pointer to static error string (do not free)

**Example:**
```c
SmilesError err = smiles_get_last_error(NULL);

// English
printf("EN: %s\n", smiles_strerror(err, "en"));

// Portuguese
printf("PT: %s\n", smiles_strerror(err, "pt-BR"));

// Spanish
printf("ES: %s\n", smiles_strerror(err, "es"));
```

---

## Accessibility

### smiles_describe_structure()

Generate semantic description of molecular structure for screen readers.

```c
char* smiles_describe_structure(const SmilesGraph* graph, const char* lang);
```

**Parameters:**
- `graph` - Graph to describe
- `lang` - Language code: `"en"`, `"pt-BR"`, or `"es"` (NULL defaults to English)

**Returns:**
- Dynamically allocated string (caller must `free()`)
- `NULL` if graph is invalid

**Example:**
```c
SmilesGraph* benzene = smiles_parse("c1ccccc1");

char* desc_en = smiles_describe_structure(benzene, "en");
printf("%s\n", desc_en);
// Output: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"

char* desc_pt = smiles_describe_structure(benzene, "pt-BR");
printf("%s\n", desc_pt);
// Output: "Molécula com 6 átomos: 6 carbonos. Contém 1 anel"

free(desc_en);
free(desc_pt);
smiles_graph_free(benzene);
```

---

## Data Structures

### SmilesGraph

Main graph structure representing parsed molecule.

```c
typedef struct {
    SmilesAtom* atoms;        // Array of atoms
    size_t num_atoms;         // Number of atoms
    size_t capacity_atoms;    // Allocated capacity
    
    // CSR (Compressed Sparse Row) representation
    size_t* row_ptr;          // Row pointers (size: num_atoms + 1)
    size_t* col_indices;      // Column indices
    SmilesBond* bonds;        // Bond data
    size_t num_edges;         // Number of edges
    size_t capacity_edges;    // Allocated capacity
    
    // Error tracking
    SmilesError last_error;   // Last error code
    size_t error_position;    // Position of error in input
} SmilesGraph;
```

**CSR Access Example:**
```c
// Iterate over neighbors of atom i
for (size_t j = graph->row_ptr[i]; j < graph->row_ptr[i+1]; j++) {
    size_t neighbor = graph->col_indices[j];
    SmilesBond bond = graph->bonds[j];
    printf("Atom %zu connects to %zu with bond type %d\n", i, neighbor, bond.type);
}
```

---

### SmilesAtom

Atom information.

```c
typedef struct {
    SmilesAtomType type;           // Element type (C, N, O, etc.)
    int charge;                     // Formal charge
    int hydrogen_count;             // Explicit hydrogen count
    SmilesStereochemistry stereochemistry; // Stereochemistry (@, @@)
    bool aromatic;                  // Aromatic flag
} SmilesAtom;
```

---

### SmilesBond

Bond information.

```c
typedef struct {
    SmilesBondType type; // SINGLE, DOUBLE, TRIPLE, AROMATIC
} SmilesBond;
```

---

## Enums

### SmilesError

Error codes (16 total).

```c
typedef enum {
    SMILES_SUCCESS = 0,
    
    // Lexical errors (100-199)
    SMILES_ERR_INVALID_CHAR = 100,
    SMILES_ERR_INVALID_TOKEN = 101,
    
    // Syntactic errors (200-299)
    SMILES_ERR_UNBALANCED_PAREN = 200,
    SMILES_ERR_UNMATCHED_RING = 201,
    SMILES_ERR_INVALID_RING = 202,
    SMILES_ERR_EMPTY_STRING = 203,
    
    // Semantic errors (300-399)
    SMILES_ERR_HYPERVALENT = 300,
    SMILES_ERR_INVALID_BOND = 301,
    SMILES_ERR_INVALID_STEREO = 302,
    
    // Resource errors (400-499)
    SMILES_ERR_OUT_OF_MEMORY = 400,
    SMILES_ERR_TOO_MANY_ATOMS = 401,
    SMILES_ERR_TOO_MANY_BONDS = 402
} SmilesError;
```

---

### SmilesAtomType

Supported atom types.

```c
typedef enum {
    SMILES_ATOM_UNKNOWN = 0,
    SMILES_ATOM_C,    // Carbon
    SMILES_ATOM_N,    // Nitrogen
    SMILES_ATOM_O,    // Oxygen
    SMILES_ATOM_S,    // Sulfur
    SMILES_ATOM_P,    // Phosphorus
    // ... more types
} SmilesAtomType;
```

---

### SmilesBondType

Bond types.

```c
typedef enum {
    SMILES_BOND_SINGLE = 1,
    SMILES_BOND_DOUBLE = 2,
    SMILES_BOND_TRIPLE = 3,
    SMILES_BOND_AROMATIC = 4
} SmilesBondType;
```

---

### SmilesStereochemistry

Stereochemistry specifications.

```c
typedef enum {
    SMILES_STEREO_NONE = 0,
    SMILES_STEREO_TETRA_CW,     // @ (clockwise)
    SMILES_STEREO_TETRA_CCW,    // @@ (counterclockwise)
    SMILES_STEREO_DB_CIS,       // / or \ (cis)
    SMILES_STEREO_DB_TRANS      // / or \ (trans)
} SmilesStereochemistry;
```

---

## Memory Management

### Best Practices

1. **Always free graphs:**
```c
SmilesGraph* g = smiles_parse("CCO");
// ... use g ...
smiles_graph_free(g); // Required!
```

2. **Check for NULL:**
```c
SmilesGraph* g = smiles_parse(input);
if (!g) {
    // Handle error
    return;
}
```

3. **Free descriptions:**
```c
char* desc = smiles_describe_structure(g, "en");
printf("%s\n", desc);
free(desc); // Required!
```

### Memory Validation

Run valgrind to check for leaks:

```bash
gcc -g -o test test.c
valgrind --leak-check=full ./test
```

libsml is validated to have **zero memory leaks**.

---

## Thread Safety

Currently libsml is **not thread-safe**. Each thread should have its own parser state.

**Safe usage:**
```c
// Thread 1
SmilesGraph* g1 = smiles_parse("CCO");
// ...

// Thread 2
SmilesGraph* g2 = smiles_parse("c1ccccc1");
// ...
```

---

## Performance Notes

1. **Zero-copy tokenizer**: Input string is not modified
2. **Static error messages**: No allocations for errors
3. **CSR representation**: Cache-friendly graph access
4. **Inline functions**: Compiler can optimize heavily

---

## See Also

- [Getting Started](../getting-started) - Quick start guide
- [Examples](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples) - Code samples
- [Architecture](../architecture/design) - Internal design
