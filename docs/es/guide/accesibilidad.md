# Características de Accesibilidad

libsml ofrece mensajes de error localizados y descripciones de estructuras en
lenguaje natural, pensadas para software orientado a tecnologías de apoyo, como
los lectores de pantalla, y para estudiantes que no hablan inglés.

Ambas características se encuentran en la cabecera opcional `smiles_i18n.h`:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
```

## Mensajes de Error Multilingües

`smiles_strerror(error, lang)` devuelve el mensaje de un código `SmilesError` en:

- **Inglés** (`"en"`; también se usa para `NULL` o cualquier código de idioma no reconocido)
- **Portugués** (`"pt-BR"` o `"pt"`)
- **Español** (`"es"` o `"es-ES"`)

La cadena devuelta es estática; no la libere. Pase solo códigos definidos en
`SmilesError`: para otros valores en el rango 0-499 la función no devuelve un
mensaje válido.

### Uso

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

    /* Salida:
     * EN: Unbalanced parentheses in branch
     * PT: Parênteses desbalanceados na ramificação
     * ES: Paréntesis desbalanceados en la ramificación
     */
    return 0;
}
```

::: warning Códigos de error de un análisis fallido
`smiles_parse()` devuelve `NULL` cuando falla y actualmente no informa qué error
se produjo: `smiles_get_last_error(NULL)` siempre devuelve
`SMILES_ERR_OUT_OF_MEMORY`. Use `smiles_strerror()` con un código de error
determinado por su propio código.
:::

## Descripciones Semánticas de Estructuras

`smiles_describe_structure(graph, lang)` genera una descripción breve que un
lector de pantalla puede leer en lugar de la cadena SMILES original. Indica el
número de átomos, los recuentos de átomos de C, O, N, S y P y, según el caso, el
número de anillos (número ciclomático `E − V + 1`) o el número de puntos de
ramificación (átomos con más de dos vecinos).

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>

int main(void) {
    SmilesGraph* benceno = smiles_parse("c1ccccc1");
    if (!benceno) return 1;

    const char* idiomas[] = {"en", "pt-BR", "es"};
    for (int i = 0; i < 3; i++) {
        char* desc = smiles_describe_structure(benceno, idiomas[i]);
        if (desc) {
            printf("%s: %s\n", idiomas[i], desc);
            smiles_free_string(desc); /* la descripción se reserva en el heap */
        }
    }

    /* Salida:
     * en: Molecule with 6 atoms: 6 carbons. Contains 1 ring
     * pt-BR: Molécula com 6 átomos: 6 carbonos. Contém 1 anel
     * es: Molécula con 6 átomos: 6 carbonos. Contiene 1 anillo
     */

    smiles_graph_free(benceno);
    return 0;
}
```

Limitaciones actuales de la descripción:

- los halógenos y otros elementos se incluyen en el número total de átomos, pero
  no se enumeran por elemento;
- el recuento de anillos supone una única molécula conexa (no se tienen en cuenta
  los fragmentos separados por `.`);
- en portugués, el plural de "anel" se escribe actualmente de forma incorrecta
  ("aneléis" en lugar de "anéis") en moléculas con más de un anillo.

## Uso en la Enseñanza

Estas características pueden ayudar en:

- la enseñanza de química en países de habla portuguesa y española;
- material didáctico accesible para estudiantes con discapacidad visual;
- software que debe exponer la estructura molecular a lectores de pantalla.

## Idiomas Soportados

| Idioma | Código | Mensajes de error | Descripciones |
|--------|--------|-------------------|---------------|
| Inglés | `en` | Todos los códigos | Sí |
| Portugués | `pt-BR` | Todos los códigos | Sí |
| Español | `es` | Todos los códigos | Sí |

## Códigos de Error

`SmilesError` (declarado en `smiles.h`) tiene `SMILES_SUCCESS` (0) y 16 códigos de
error, agrupados por rango:

| Rango | Categoría | Códigos |
|-------|-----------|---------|
| 100-199 | Léxico | carácter inválido, fin inesperado de la entrada, átomo entre corchetes malformado, número de anillo inválido |
| 200-299 | Sintáctico | paréntesis desbalanceados, anillo sin cerrar, número de anillo duplicado, enlace inválido, entrada vacía, enlace duplicado, enlace de un átomo consigo mismo |
| 300-399 | Semántico | valencia excedida, estereoquímica inválida, aromaticidad inválida |
| 400-499 | Recursos | memoria insuficiente, desbordamiento de pila del parser |

## Rendimiento

- **Búsqueda del mensaje de error**: O(1), tablas estáticas de cadenas, sin reserva de memoria.
- **Generación de la descripción**: O(V), una reserva de 512 bytes en el heap por llamada.

## Ejemplos

Consulte `examples/example_i18n_a11y.c` en el repositorio para ver una demostración completa.

## Contribuir con Traducciones

Las contribuciones para otros idiomas son bienvenidas. Consulte
[CONTRIBUTING.md](https://github.com/CaioDamascenoAlves/libsml/blob/master/CONTRIBUTING.md)
para conocer las pautas.
