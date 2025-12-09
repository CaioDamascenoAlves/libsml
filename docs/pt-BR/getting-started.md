# Começando

## Instalação

libsml é uma biblioteca header-only. Simplesmente inclua o arquivo de cabeçalho no seu projeto:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

### Requisitos

- Compilador compatível com C99 (GCC, Clang, MSVC)
- Biblioteca padrão C
- Sem dependências externas

## Início Rápido

### Parsing Básico

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Analisar uma molécula simples (etanol)
    SmilesGraph* grafo = smiles_parse("CCO");
    
    if (grafo == NULL) {
        fprintf(stderr, "Falha ao analisar SMILES\n");
        return 1;
    }
    
    printf("Molécula analisada com %zu átomos\n", grafo->num_atoms);
    printf("Número de ligações: %zu\n", grafo->num_edges);
    
    smiles_graph_free(grafo);
    return 0;
}
```

### Compilar e Executar

```bash
gcc -std=c99 -O2 -o exemplo exemplo.c
./exemplo
```

Saída:
```
Molécula analisada com 3 átomos
Número de ligações: 2
```

## Tratamento de Erros

libsml fornece mensagens de erro multilíngues:

```c
SmilesGraph* grafo = smiles_parse("C(C)(C)(C)(C)C"); // Inválido: carbono hipervalente

if (grafo == NULL) {
    SmilesError erro = smiles_get_last_error(NULL);
    
    // Obter erro em inglês
    const char* msg_en = smiles_strerror(erro, "en");
    printf("EN: %s\n", msg_en);
    
    // Obter erro em português
    const char* msg_pt = smiles_strerror(erro, "pt-BR");
    printf("PT: %s\n", msg_pt);
    
    // Obter erro em espanhol
    const char* msg_es = smiles_strerror(erro, "es");
    printf("ES: %s\n", msg_es);
}
```

## Casos de Uso Comuns

### 1. Validação de Moléculas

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

### 2. Contagem de Átomos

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

### 3. Análise de Grafos

```c
void analisar_grafo(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    if (!grafo) return;
    
    printf("Átomos: %zu\n", grafo->num_atoms);
    printf("Ligações: %zu\n", grafo->num_edges);
    
    // Acessar representação CSR
    for (size_t i = 0; i < grafo->num_atoms; i++) {
        size_t grau = grafo->row_ptr[i+1] - grafo->row_ptr[i];
        printf("Átomo %zu tem grau %zu\n", i, grau);
    }
    
    smiles_graph_free(grafo);
}
```

## Dicas de Performance

### 1. Reutilizar Estado do Parser (Funcionalidade Futura)

Atualmente cada análise cria um novo grafo. Para processamento em lote:

```c
// Analisar múltiplas moléculas
const char* moleculas[] = {"CCO", "c1ccccc1", "CC(C)C"};
for (int i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse(moleculas[i]);
    if (g) {
        // Processar...
        smiles_graph_free(g);
    }
}
```

### 2. Gerenciamento de Memória

Sempre libere grafos após o uso:

```c
SmilesGraph* grafo = smiles_parse("CCO");
// ... usar grafo ...
smiles_graph_free(grafo); // Importante!
```

### 3. Flags de Compilação

Para máxima performance:

```bash
gcc -std=c99 -O3 -march=native -mtune=native -flto -o rapido exemplo.c
```

## Próximos Passos

- Leia o guia de [Arquitetura](/pt-BR/architecture/design)
- Explore [Recursos de Acessibilidade](/pt-BR/guide/acessibilidade)
- Confira os [Exemplos](https://github.com/CaioDamascenoAlves/libsml/tree/master/examples)
- Execute os [Benchmarks](/pt-BR/benchmarks/datasets)

## Suporte

- GitHub Issues: [Reportar um bug](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentação: [Site VitePress](https://caio.dev/libsml)
- Licença: MIT
