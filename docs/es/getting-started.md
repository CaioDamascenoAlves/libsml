# Comenzando

## Instalación

libsml es una biblioteca header-only (estilo stb). Copie `include/smiles.h` en
su proyecto y, en **exactamente un** archivo fuente, defina la macro de
implementación antes de incluirlo:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

Por sí solo, `smiles.h` convierte SMILES en grafos CSR y realiza validación de
valencia, percepción de anillos y detección de aromaticidad. Tres módulos
opcionales añaden funcionalidades; cada uno incluye `smiles.h` por su cuenta y
tiene su propia macro de implementación:

| Encabezado | Macro de implementación | Proporciona |
|------------|-------------------------|-------------|
| `smiles_properties.h` | `SMILES_PROPERTIES_IMPLEMENTATION` | LogP, TPSA, masa molecular, conteo de enlaces de hidrógeno, Lipinski |
| `smiles_algorithms.h` | `SMILES_ALGORITHMS_IMPLEMENTATION` | Algoritmos de grafos (centralidad, comunidades, caminos mínimos, búsqueda de subestructuras) |
| `smiles_i18n.h` | `SMILES_I18N_IMPLEMENTATION` | Mensajes de error en inglés, portugués y español; descripciones estructurales |

### Requisitos

- Compilador compatible con C99 (GCC, Clang, MSVC)
- Biblioteca estándar de C
- Sin dependencias externas

## Inicio Rápido

### Análisis Básico

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(void) {
    /* Analizar una molécula simple (etanol) */
    SmilesGraph* grafo = smiles_parse("CCO");

    if (grafo == NULL) {
        fprintf(stderr, "Error al analizar SMILES\n");
        return 1;
    }

    printf("Molécula analizada con %d átomos\n", smiles_atom_count(grafo));
    /* El CSR almacena cada enlace en ambos sentidos */
    printf("Número de enlaces: %d\n", smiles_bond_count(grafo) / 2);

    smiles_graph_free(grafo);
    return 0;
}
```

### Compilar y Ejecutar

```bash
gcc -std=c99 -O2 -Iinclude -o ejemplo ejemplo.c -lm
./ejemplo
```

Salida:
```
Molécula analizada con 3 átomos
Número de enlaces: 2
```

## Manejo de Errores

`smiles_parse()` devuelve `NULL` ante cualquier entrada inválida (error de
sintaxis, violación de valencia, autoenlace como `C11`, enlace duplicado como
`C1C1`, cierre de anillo sin pareja como `C1CC`) y ante un fallo de asignación
de memoria:

```c
SmilesGraph* grafo = smiles_parse("C(C)(C)(C)(C)C"); /* Inválido: carbono pentavalente */

if (grafo == NULL) {
    printf("SMILES inválido\n");
}
```

::: warning Limitación actual
La causa específica de un fallo de análisis todavía no se informa:
`smiles_get_last_error(NULL)` siempre devuelve `SMILES_ERR_OUT_OF_MEMORY`. Trate
un resultado `NULL` como "entrada inválida o no analizable".
:::

El módulo `smiles_i18n.h` traduce cualquier código `SmilesError` al inglés, al
portugués o al español:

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

Salida:
```
EN: Ring closure marker without matching pair
PT: Marcador de fechamento de anel sem par correspondente
ES: Marcador de cierre de anillo sin par correspondiente
```

## Casos de Uso Comunes

### 1. Validación de Moléculas

```c
bool valido = smiles_validate("c1ccccc1");   /* true */
bool invalido = smiles_validate("C1CC");     /* false: anillo sin cerrar */
```

### 2. Conteo de Átomos

```c
void contar_atomos(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    int i;
    if (!grafo) return;

    for (i = 0; i < grafo->num_atoms; i++) {
        printf("Átomo %d: tipo=%d\n", i, (int)grafo->atoms[i].type);
    }

    smiles_graph_free(grafo);
}
```

### 3. Análisis de Grafos

```c
void analizar_grafo(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    int i;
    if (!grafo) return;

    printf("Átomos: %d\n", grafo->num_atoms);
    printf("Enlaces: %d\n", grafo->num_edges / 2);

    /* Acceder a la representación CSR */
    for (i = 0; i < grafo->num_atoms; i++) {
        int grado = grafo->row_ptr[i + 1] - grafo->row_ptr[i];
        printf("Átomo %d tiene grado %d\n", i, grado);
    }

    smiles_graph_free(grafo);
}
```

### 4. Anillos y Aromaticidad

`smiles_parse()` no realiza la percepción de anillos. Solicítela con `smiles_parse_ex()`:

```c
SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_FULL_VALIDATION);
if (g) {
    printf("Anillos del SSSR: %d\n", g->ring_count);              /* 2 */
    printf("Familias de anillos: %d\n", smiles_urf_count(g));   /* 2 */
    printf("Anillo más pequeño en el átomo 0: %d\n",
           smiles_atom_smallest_ring(g, 0));                     /* 6 */
    smiles_graph_free(g);
}
```

La percepción de anillos calcula una base mínima de ciclos (SSSR), los ciclos
relevantes y las Familias Únicas de Anillos (URFs); consulte
[Ring Perception](/api/reference#ring-perception).

## Consejos de Rendimiento

### 1. Elija el Nivel de Validación

Cada nivel añade trabajo. Rendimiento en un hilo sobre ChEMBL (2,85M moléculas,
AMD Ryzen 5 5500U, [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):

| Llamada | Nivel | 1 hilo |
|---------|-------|--------|
| `smiles_parse_ex(s, SMILES_PARSE_SYNTAX_ONLY)` | `0x00` | 0,83M mol/s |
| `smiles_parse(s)` | `0x01` (valencia) | 0,63M mol/s |
| `smiles_parse_ex(s, SMILES_PARSE_FULL_VALIDATION)` † | `0x07` | 0,42M mol/s |

† Provisional: medido con la percepción de anillos anterior, que no calculaba un SSSR verdadero. Nueva medición pendiente tras la corrección de la percepción de anillos.

### 2. Análisis por Lotes con una Arena

`smiles_parse_into()` coloca cada grafo en una arena del llamador, de modo que un
lote necesita una sola asignación en lugar de una por molécula:

```c
const char* moleculas[] = {"CCO", "c1ccccc1", "CC(C)C"};
SmilesArena arena;
int i;

smiles_arena_init(&arena, 1 << 20); /* 1 MiB */
for (i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse_into(moleculas[i], &arena,
                                       SMILES_PARSE_VALIDATE_VALENCE);
    if (g) {
        /* Procesar... */
    }
    smiles_arena_reset(&arena);
}
smiles_arena_destroy(&arena);
```

Si activa `SMILES_PARSE_DETECT_RINGS`, llame a `smiles_graph_free(g)` antes de
`smiles_arena_reset()`: los datos de anillos siempre se asignan en el heap.

### 3. Gestión de Memoria

Libere siempre los grafos devueltos por `smiles_parse()` y `smiles_parse_ex()`:

```c
SmilesGraph* grafo = smiles_parse("CCO");
/* ... usar grafo ... */
smiles_graph_free(grafo);
```

### 4. Flags de Compilación

Para máximo rendimiento:

```bash
gcc -std=c99 -O3 -march=native -flto -Iinclude -o rapido ejemplo.c -lm
```

## Próximos Pasos

- Lea la [Referencia de la API](/api/reference)
- Lea la guía de [Arquitectura](/architecture/design)
- Explore las [Características de Accesibilidad](/es/guide/accesibilidad)
- Vea los [Ejemplos](/examples/)
- Consulte los [Benchmarks](/benchmarks/performance)

## Soporte

- GitHub Issues: [Reportar un error](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentación: [Sitio de libsml](https://caiodamascenoalves.github.io/libsml/)
- Licencia: MIT
