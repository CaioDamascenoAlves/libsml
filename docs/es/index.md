# libsml

Biblioteca de análisis SMILES de alto rendimiento en C

## Características Principales

- **Rápido**: 1.358M moléculas/segundo (123× más rápido que RDKit)
- **Ligero**: Header-only, cero dependencias
- **Portable**: C99 puro
- **Multilingüe**: Mensajes de error en 3 idiomas (en, pt-BR, es)
- **Accesible**: Descripciones semánticas para lectores de pantalla

## Instalación Rápida

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Analizar una molécula SMILES
    SmilesGraph* etanol = smiles_parse("CCO");
    
    if (etanol == NULL) {
        // Obtener error en español
        SmilesError error = smiles_get_last_error(NULL);
        const char* msg = smiles_strerror(error, "es");
        printf("Error: %s\n", msg);
        return 1;
    }
    
    // Generar descripción accesible
    char* desc = smiles_describe_structure(etanol, "es");
    printf("Descripción: %s\n", desc);
    // Salida: "Molécula con 3 átomos: 2 carbonos, 1 oxígeno. Cadena lineal"
    
    free(desc);
    smiles_graph_free(etanol);
    return 0;
}
```

## Rendimiento

Benchmark en el dataset Tox21 (7.831 moléculas):

| Biblioteca | Throughput | Speedup |
|------------|------------|---------|
| RDKit (con sanitización) | 11.003 mol/s | 1× |
| RDKit (sin sanitización) | 64.890 mol/s | 5.9× |
| **libsml** | **1.358.892 mol/s** | **123×** |

## Accesibilidad

libsml es la **primera biblioteca de quimioinformática** con soporte nativo para:

- Mensajes de error multilingües (pt-BR, en, es)
- Descripciones semánticas para lectores de pantalla
- Interfaz accesible para estudiantes con discapacidad visual

Ver [Guía de Accesibilidad](guide/accesibilidad.md) para más detalles.

## Documentación

- [Comenzando](getting-started.md)
- [Arquitectura](architecture/design.md)
- [Accesibilidad](guide/accesibilidad.md)

## Licencia

MIT License - ver [LICENSE](../LICENSE) para detalles.
