# Comenzando

## Instalación

libsml es una biblioteca header-only. Simplemente incluya el archivo de encabezado en su proyecto:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

### Requisitos

- Compilador compatible con C99 (GCC, Clang, MSVC)
- Biblioteca estándar C
- Sin dependencias externas

## Inicio Rápido

### Análisis Básico

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Analizar una molécula simple (etanol)
    SmilesGraph* grafo = smiles_parse("CCO");
    
    if (grafo == NULL) {
        fprintf(stderr, "Error al analizar SMILES\n");
        return 1;
    }
    
    printf("Molécula analizada con %zu átomos\n", grafo->num_atoms);
    printf("Número de enlaces: %zu\n", grafo->num_edges);
    
    smiles_graph_free(grafo);
    return 0;
}
```

### Compilar y Ejecutar

```bash
gcc -std=c99 -O2 -o ejemplo ejemplo.c
./ejemplo
```

Salida:
```
Molécula analizada con 3 átomos
Número de enlaces: 2
```

## Manejo de Errores

libsml proporciona mensajes de error multilingües:

```c
SmilesGraph* grafo = smiles_parse("C(C)(C)(C)(C)C"); // Inválido: carbono hipervalente

if (grafo == NULL) {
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

## Casos de Uso Comunes

### 1. Validación de Moléculas

```c
bool is_valid_smiles(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    bool valido = (grafo != NULL);
    if (valido) {
        smiles_graph_free(grafo);
    }
    return valido;
}
```

### 2. Conteo de Átomos

```c
void contar_atomos(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    if (!grafo) return;
    
    for (size_t i = 0; i < grafo->num_atoms; i++) {
        printf("Átomo %zu: tipo=%d\n", i, grafo->atoms[i].type);
    }
    
    smiles_graph_free(grafo);
}
```

### 3. Análisis de Grafos

```c
void analizar_grafo(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    if (!grafo) return;
    
    printf("Átomos: %zu\n", grafo->num_atoms);
    printf("Enlaces: %zu\n", grafo->num_edges);
    
    // Acceder a representación CSR
    for (size_t i = 0; i < grafo->num_atoms; i++) {
        size_t grado = grafo->row_ptr[i+1] - grafo->row_ptr[i];
        printf("Átomo %zu tiene grado %zu\n", i, grado);
    }
    
    smiles_graph_free(grafo);
}
```

## Consejos de Rendimiento

### 1. Reutilizar Estado del Parser (Funcionalidad Futura)

Actualmente cada análisis crea un nuevo grafo. Para procesamiento por lotes:

```c
// Analizar múltiples moléculas
const char* moleculas[] = {"CCO", "c1ccccc1", "CC(C)C"};
for (int i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse(moleculas[i]);
    if (g) {
        // Procesar...
        smiles_graph_free(g);
    }
}
```

### 2. Gestión de Memoria

Siempre libere grafos después del uso:

```c
SmilesGraph* grafo = smiles_parse("CCO");
// ... usar grafo ...
smiles_graph_free(grafo); // ¡Importante!
```

### 3. Flags de Compilación

Para máximo rendimiento:

```bash
gcc -std=c99 -O3 -march=native -mtune=native -flto -o rapido ejemplo.c
```

## Próximos Pasos

- Lea la guía de [Arquitectura](/es/architecture/design)
- Explore [Características de Accesibilidad](/es/guide/accesibilidad)
- Revise los [Ejemplos](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples)
- Ejecute los [Benchmarks](/es/benchmarks/datasets)

## Soporte

- GitHub Issues: [Reportar un error](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentación: [Sitio VitePress](https://caio.dev/libsml)
- Licencia: MIT
