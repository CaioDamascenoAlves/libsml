# Características de Accesibilidad

libsml está diseñado para ser accesible a todos los usuarios, incluidos aquellos que utilizan tecnologías de asistencia como lectores de pantalla.

## Mensajes de Error Multilingües

Los mensajes de error están disponibles en tres idiomas:

- **Inglés** (predeterminado)
- **Portugués** (pt-BR)
- **Español** (es)

### Uso

```c
#include "smiles.h"

SmilesGraph* graph = smiles_parse("invalid");
if (graph == NULL) {
    SmilesError error = smiles_get_last_error(NULL);
    
    // Obtener error en inglés
    const char* msg_en = smiles_strerror(error, "en");
    printf("EN: %s\n", msg_en);
    
    // Obtener error en portugués
    const char* msg_pt = smiles_strerror(error, "pt-BR");
    printf("PT: %s\n", msg_pt);
    
    // Obtener error en español
    const char* msg_es = smiles_strerror(error, "es");
    printf("ES: %s\n", msg_es);
}
```

## Descripciones Semánticas de Estructuras

libsml puede generar descripciones legibles de estructuras moleculares, haciéndolo accesible para investigadores con discapacidad visual:

```c
SmilesGraph* benceno = smiles_parse("c1ccccc1");

// Descripción en inglés
char* desc_en = smiles_describe_structure(benceno, "en");
printf("%s\n", desc_en);
// Salida: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"

// Descripción en español
char* desc_es = smiles_describe_structure(benceno, "es");
printf("%s\n", desc_es);
// Salida: "Molécula con 6 átomos: 6 carbonos. Contiene 1 anillo"

free(desc_en);
free(desc_es);
smiles_graph_free(benceno);
```

## Beneficios para la Educación

Estas características hacen que libsml sea ideal para:

- **Educación en química** en países no anglófonos
- **Aprendizaje inclusivo** para estudiantes con discapacidad visual
- **Compatibilidad con lectores de pantalla** para software accesible
- **Colaboración internacional** con soporte multilingüe consistente

## Idiomas Soportados

| Idioma | Código | Estado |
|--------|--------|--------|
| Inglés | `en` | Completo |
| Portugués | `pt-BR` | Completo |
| Español | `es` | Completo |

## Códigos de Error

libsml utiliza un sistema de errores estructurado con 16 códigos de error:

| Rango | Categoría | Descripción |
|-------|-----------|-------------|
| 100-199 | Léxico | Caracteres inválidos, tokens |
| 200-299 | Sintáctico | Paréntesis desbalanceados, anillos |
| 300-399 | Semántico | Hipervalencia, enlaces inválidos |
| 400-499 | Recursos | Fallos de asignación de memoria |

## Rendimiento

Las características de accesibilidad tienen una sobrecarga mínima de rendimiento:

- **Búsqueda de error**: O(1) con arrays estáticos
- **Generación de descripción**: O(V + E) donde V = átomos, E = enlaces
- **Cero asignaciones** para mensajes de error (cadenas estáticas)

## Ejemplos

Ver `examples/example_i18n_a11y.c` para una demostración completa de las características de accesibilidad.

## Contribuyendo con Traducciones

¡Aceptamos contribuciones para idiomas adicionales! Ver [CONTRIBUTING.md](../../CONTRIBUTING.md) para pautas.
