# Accessibility Features

libsml provides localized error messages and plain-language structure
descriptions, intended for software that targets assistive technologies such as
screen readers and for non-English-speaking learners.

Both features live in the opt-in header `smiles_i18n.h`:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
```

## Multilingual Error Messages

`smiles_strerror(error, lang)` returns the message for a `SmilesError` code in:

- **English** (`"en"`; also used for `NULL` or any unrecognized language code)
- **Portuguese** (`"pt-BR"` or `"pt"`)
- **Spanish** (`"es"` or `"es-ES"`)

The returned string is static; do not free it. Pass only codes defined in
`SmilesError`: for other values in the range 0-499 the function does not return
a valid message.

### Usage

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>

int main(void) {
    SmilesError error = SMILES_ERR_UNBALANCED_PARENTHESES;

    printf("EN: %s\n", smiles_strerror(error, "en"));
    printf("PT: %s\n", smiles_strerror(error, "pt-BR"));
    printf("ES: %s\n", smiles_strerror(error, "es"));

    /* Output:
     * EN: Unbalanced parentheses in branch
     * PT: Parênteses desbalanceados na ramificação
     * ES: Paréntesis desbalanceados en la ramificación
     */
    return 0;
}
```

::: warning Error codes of failed parses
`smiles_parse()` returns `NULL` on failure and does not currently report which
error occurred: `smiles_get_last_error(NULL)` always returns
`SMILES_ERR_OUT_OF_MEMORY`. Use `smiles_strerror()` with an error code that your
own code has determined.
:::

## Semantic Structure Descriptions

`smiles_describe_structure(graph, lang)` produces a short description that a
screen reader can read instead of the raw SMILES string. It reports the atom
count, the counts of C, O, N, S and P atoms, and either the number of rings
(cyclomatic number `E − V + 1`) or the number of branch points (atoms with more
than two neighbours).

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>

int main(void) {
    SmilesGraph* benzene = smiles_parse("c1ccccc1");
    if (!benzene) return 1;

    const char* langs[] = {"en", "pt-BR", "es"};
    for (int i = 0; i < 3; i++) {
        char* desc = smiles_describe_structure(benzene, langs[i]);
        if (desc) {
            printf("%s: %s\n", langs[i], desc);
            smiles_free_string(desc); /* the description is heap-allocated */
        }
    }

    /* Output:
     * en: Molecule with 6 atoms: 6 carbons. Contains 1 ring
     * pt-BR: Molécula com 6 átomos: 6 carbonos. Contém 1 anel
     * es: Molécula con 6 átomos: 6 carbonos. Contiene 1 anillo
     */

    smiles_graph_free(benzene);
    return 0;
}
```

Current limitations of the description:

- halogens and other elements are included in the total atom count but not listed
  by element;
- the ring count assumes a single connected molecule (`.`-separated fragments are
  not taken into account);
- the Portuguese plural of "anel" is currently misspelled ("aneléis" instead of
  "anéis") for molecules with more than one ring.

## Use in Education

These features can help with:

- chemistry teaching in Portuguese- and Spanish-speaking countries;
- accessible teaching material for students with visual impairments;
- software that must expose molecular structure to screen readers.

## Supported Languages

| Language | Code | Error messages | Descriptions |
|----------|------|----------------|--------------|
| English | `en` | All codes | Yes |
| Portuguese | `pt-BR` | All codes | Yes |
| Spanish | `es` | All codes | Yes |

## Error Codes

`SmilesError` (declared in `smiles.h`) has `SMILES_SUCCESS` (0) plus 16 error
codes grouped by range:

| Code Range | Category | Codes |
|------------|----------|-------|
| 100-199 | Lexical | invalid character, unexpected end of input, malformed bracket atom, invalid ring number |
| 200-299 | Syntactic | unbalanced parentheses, unclosed ring, duplicate ring number, invalid bond, empty input, duplicate bond, self bond |
| 300-399 | Semantic | valence exceeded, invalid stereochemistry, invalid aromaticity |
| 400-499 | Resource | out of memory, parser stack overflow |

## Performance

- **Error lookup**: O(1), static string tables, no allocation.
- **Description generation**: O(V), one 512-byte heap allocation per call.

## Examples

See `examples/example_i18n_a11y.c` in the repository for a complete demonstration.

## Contributing Translations

Contributions for additional languages are welcome. See
[CONTRIBUTING.md](https://github.com/CaioDamascenoAlves/libsml/blob/master/CONTRIBUTING.md)
for guidelines.
