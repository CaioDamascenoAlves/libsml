# libsml

Biblioteca de análisis SMILES de alto rendimiento en C

## Características Principales

- **Rápido**: parse → grafo CSR a hasta 5,0M mol/s (12 threads; 0,83M mol/s en un solo hilo); 19–59× más rápido que RDKit y ~22× más rápido que OpenBabel †
- **Compacto**: ~1,9 KB por molécula mantenida en memoria, frente a ~23 KB en RDKit y ~14 KB en OpenBabel
- **Percepción de anillos correcta**: base mínima de ciclos (SSSR) verdadera, Relevant Cycles y Unique Ring Families; 0 divergencias respecto a RingDecomposerLib en 2.854.815 moléculas de ChEMBL 36
- **Ligero**: Header-only, cero dependencias
- **Portable**: C99 puro
- **Multilingüe**: Mensajes de error en 3 idiomas (en, pt-BR, es)
- **Accesible**: Descripciones semánticas para lectores de pantalla

## Instalación Rápida

```c
#define SMILES_IMPLEMENTATION
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"   /* módulo opcional; incluye smiles.h */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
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

Benchmark en el dataset Tox21 (7.831 moléculas), AMD Ryzen 5 5500U; cifras reproducibles en [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md):

| Comparación (single-thread) | libsml | RDKit 2025.09.3 | Speedup |
|-----------------------------|--------|-----------------|---------|
| Parsing sintáctico | 1.350.000 mol/s | 69.694 (`sanitize=False`) | **~19×** |
| Pipeline completo (valencia+anillos+aromaticidad) † | 700.000 mol/s | 11.775 (`sanitize=True`) | **~59×** |

Frente a OpenBabel 3.1.0 (`readstring`, 31.473 mol/s), el pipeline completo es ~22× más rápido †.

† Provisional: medido con la percepción de anillos anterior, que no calculaba un SSSR verdadero. Se medirá de nuevo tras la corrección.

## Accesibilidad

libsml ofrece soporte nativo (módulo opcional `smiles_i18n.h`) para:

- Mensajes de error multilingües (pt-BR, en, es)
- Descripciones semánticas para lectores de pantalla
- Interfaz accesible para estudiantes con discapacidad visual

Ver [Guía de Accesibilidad](guide/accesibilidad.md) para más detalles.

## Documentación

- [Comenzando](getting-started.md)
- [Arquitectura](/architecture/design)
- [Accesibilidad](guide/accesibilidad.md)

## Licencia

MIT License - ver [LICENSE](https://github.com/CaioDamascenoAlves/libsml/blob/master/LICENSE) para detalles.
