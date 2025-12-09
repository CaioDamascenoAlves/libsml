# libsml

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build Status](https://img.shields.io/badge/build-passing-brightgreen.svg)]()
[![C Standard](https://img.shields.io/badge/C-C99-blue.svg)]()

Uma biblioteca C99 minimalista, header-only e de alta performance para parsing de notação SMILES.

## O Que É?

`libsml` é uma implementação data-oriented de parser SMILES (Simplified Molecular Input Line Entry System), projetada para:

- **Header-only**: Zero build system, fácil de integrar (estilo stb).
- **Zero dependências**: C99 puro e `stdlib`.
- **Performance Extrema**: Throughput de parsing superior a 1.3 milhão de moléculas por segundo.
- **Footprint Mínimo**: Design com foco em eficiência de memória (arena allocation).
- **Escopo Restrito**: Foco em parsing puro para máxima velocidade.
- **Multilíngue**: Mensagens de erro em Inglês, Português e Espanhol.
- **Acessível**: Descrições semânticas para leitores de tela.

## Performance

`libsml` é significativamente mais rápida que toolkits de propósito geral como o RDKit. Em um benchmark com o dataset Tox21 (7.831 moléculas) em um processador AMD Ryzen 9 5900X, os resultados foram:

| Toolkit                   | Throughput (mol/s) | Speedup vs. RDKit (padrão) |
|---------------------------|--------------------|----------------------------|
| RDKit (com sanitização)   | 11,003             | 1.0×                         |
| RDKit (sem sanitização)  | 64,890             | 5.9×                         |
| **libsml (parsing puro)** | **1,358,892**        | **123.5×**                   |

Esta performance é alcançada através de um design focado em `zero-copy`, `data-oriented design` e otimizações de baixo nível.

## Features Completas

### Parsing e Canonicalização
- Parsing completo de SMILES (átomos, ligações, anéis, ramificações)
- Canonicalização usando algoritmo de Morgan extendido
- Suporte para átomos bracket com isótopos, cargas e estereoquímica
- Validação de valência química (21 testes)
- Parsing de hidrogênios explícitos

### Percepção de Estrutura
- **Percepção de Anéis (SSSR)**: Detecção de anéis usando algoritmo BFS com fórmula de Euler
  - Throughput: 558.054 moléculas/segundo
  - Suporte para anéis simples, fundidos, em ponte e spiro
  - Armazena tamanhos e índices dos átomos de cada anel
  - Testado em 16 casos (benzeno, naftaleno, cubano, colesterol, etc.)
- Detecção de quiralidade (`@` e `@@`)
- Parsing de isótopos ([13C], [2H], [15N], [18O])

### Internacionalização e Acessibilidade
- Mensagens de erro em 3 idiomas (EN, PT-BR, ES)
- Descrições semânticas para leitores de tela
- 16 códigos de erro estruturados
- API multilíngue `smiles_strerror()` e `smiles_describe_structure()`

### Performance e Qualidade
- 68 testes unitários (100% passing)
- Benchmarks no dataset Tox21 (7.831 moléculas)
- Zero memory leaks (validado com valgrind)
- Header-only, zero dependências
- Arena allocation para eficiência de memória

## Quickstart

```c
#define SMILES_IMPLEMENTATION
#include "include/smiles.h"
#include <stdio.h>

int main() {
    // Exemplo 1: Parsing
    SmilesGraph* graph = smiles_parse("CCO"); // Etanol
    if (graph) {
        printf("Etanol: %d átomos, %d ligações\n", graph->num_atoms, graph->num_bonds);
        smiles_graph_free(graph);
    }

    // Exemplo 2: Canonicalização
    char* canonical_smiles = smiles_canonicalize("C(C)O"); // Isopropanol
    if (canonical_smiles) {
        printf("SMILES Canônico para C(C)O: %s\n", canonical_smiles);
        smiles_free_string(canonical_smiles);
    }
    
    // Exemplo 3: Internacionalização (i18n)
    SmilesError err = SMILES_ERR_VALENCE_EXCEEDED;
    printf("EN: %s\n", smiles_strerror(err, "en"));
    printf("PT: %s\n", smiles_strerror(err, "pt-BR"));
    printf("ES: %s\n", smiles_strerror(err, "es"));
    
    // Exemplo 4: Acessibilidade (descrições semânticas)
    graph = smiles_parse("c1ccccc1"); // Benzeno
    if (graph) {
        char* desc = smiles_describe_structure(graph, "pt-BR");
        printf("Descrição: %s\n", desc);
        // Output: "Molécula com 6 átomos: 6 carbonos. Contém 1 anel"
        smiles_free_string(desc);
        smiles_graph_free(graph);
    }
    
    // Exemplo 5: Percepção de Anéis (SSSR)
    graph = smiles_parse("c1ccc2ccccc2c1"); // Naftaleno
    if (graph) {
        printf("Naftaleno: %d anéis detectados\n", graph->ring_count);
        for (int i = 0; i < graph->ring_count; i++) {
            printf("  Anel %d: %d átomos\n", i+1, graph->ring_sizes[i]);
        }
        // Output: "Naftaleno: 2 anéis detectados"
        //         "  Anel 1: 6 átomos"
        //         "  Anel 2: 6 átomos"
        smiles_graph_free(graph);
    }
    
    return 0;
}
```

## Acessibilidade e Internacionalização

A `libsml` é a primeira biblioteca de quimioinformática projetada com acessibilidade e inclusão como prioridades:

### Suporte Multilíngue

Mensagens de erro e descrições estão disponíveis em três idiomas:

```c
// Mensagens de erro localizadas
const char* msg_en = smiles_strerror(error_code, "en");      // English
const char* msg_pt = smiles_strerror(error_code, "pt-BR");   // Português
const char* msg_es = smiles_strerror(error_code, "es");      // Español
```

### Descrições Semânticas para Leitores de Tela

Em vez de ouvir "c um c c c c c um", cientistas com deficiência visual podem agora entender estruturas moleculares:

```c
// Benzeno (c1ccccc1)
char* desc = smiles_describe_structure(graph, "pt-BR");
// Output: "Molécula com 6 átomos: 6 carbonos. Contém 1 anel"

// Etanol (CCO)
desc = smiles_describe_structure(graph, "en");
// Output: "Molecule with 3 atoms: 2 carbons, 1 oxygen. Linear chain"
```

**Benefícios:**
- **Educação**: Pode ser usado em escolas brasileiras com mensagens em português
- **Democratização**: Acessível para América Latina e países lusófonos
- **Inclusão**: Primeira biblioteca química acessível para pessoas com deficiência visual

Veja `examples/example_i18n_a11y.c` para demonstração completa.

## Instalação

Como uma biblioteca header-only, basta copiar `include/smiles.h` para o seu projeto.

Para compilar os testes e benchmarks incluídos:
```bash
# Clone o repositório
git clone https://github.com/CaioDamascenoAlves/libsml.git
cd libsml

# Compile e rode os testes
make test

# Rode a pipeline de benchmark (requer Python e RDKit)
# Veja tools/benchmarks/benchmark.py para detalhes
python3 tools/benchmarks/benchmark.py
```

## Roadmap de Alto Nível

O foco atual do desenvolvimento está em:

1.  **Robustez e Validação Semântica**: Implementar validação de quiralidade e valência química.
2.  **Algoritmos Fundamentais**: Adicionar percepção de anéis (SSSR) e aromaticidade.
3.  **Ecossistema**: Criar bindings para Python.

Para um roadmap detalhado, veja o arquivo [TODO.md](TODO.md).

## Contribuindo

Contribuições são bem-vindas. Por favor, leia [CONTRIBUTING.md](CONTRIBUTING.md) para diretrizes. O projeto também usa agentes de IA para auxiliar no desenvolvimento, com prompts padronizados em `tools/agents/`.

## Licença

Este projeto é licenciado sob a licença MIT. Veja o arquivo [LICENSE](LICENSE) para mais detalhes.