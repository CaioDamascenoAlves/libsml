# Accessibility Features

libsml is designed to be accessible to all users, including those using assistive technologies like screen readers.

## Multilingual Error Messages

Error messages are available in three languages:

- **English** (default)
- **Portuguese** (pt-BR)
- **Spanish** (es)

### Usage

```c
#include "smiles.h"

SmilesGraph* graph = smiles_parse("invalid");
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

## Semantic Structure Descriptions

libsml can generate human-readable descriptions of molecular structures, making it accessible to visually impaired researchers:

```c
SmilesGraph* benzene = smiles_parse("c1ccccc1");

// English description
char* desc_en = smiles_describe_structure(benzene, "en");
printf("%s\n", desc_en);
// Output: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"

// Portuguese description
char* desc_pt = smiles_describe_structure(benzene, "pt-BR");
printf("%s\n", desc_pt);
// Output: "Molécula com 6 átomos: 6 carbonos. Contém 1 anel"

free(desc_en);
free(desc_pt);
smiles_graph_free(benzene);
```

## Benefits for Education

These features make libsml ideal for:

- **Chemistry education** in non-English speaking countries
- **Inclusive learning** for students with visual impairments
- **Screen reader compatibility** for accessible software
- **International collaboration** with consistent multilingual support

## Supported Languages

| Language | Code | Status |
|----------|------|--------|
| English | `en` | Complete |
| Portuguese | `pt-BR` | Complete |
| Spanish | `es` | Complete |

## Error Codes

libsml uses a structured error system with 16 error codes:

| Code Range | Category | Description |
|------------|----------|-------------|
| 100-199 | Lexical | Invalid characters, tokens |
| 200-299 | Syntactic | Unbalanced parentheses, rings |
| 300-399 | Semantic | Hypervalence, invalid bonds |
| 400-499 | Resource | Memory allocation failures |

## Performance

The accessibility features have minimal performance overhead:

- **Error lookup**: O(1) with static arrays
- **Description generation**: O(V + E) where V = atoms, E = bonds
- **Zero allocations** for error messages (static strings)

## Examples

See `examples/example_i18n_a11y.c` for a complete demonstration of accessibility features.

## Contributing Translations

We welcome contributions for additional languages! See [CONTRIBUTING.md](../CONTRIBUTING.md) for guidelines.
