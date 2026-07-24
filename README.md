# libsml

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build Status](https://img.shields.io/badge/build-passing-brightgreen.svg)]()
[![C Standard](https://img.shields.io/badge/C-C99-blue.svg)]()

Uma biblioteca C99 de alta performance para parsing SMILES e análise avançada de grafos moleculares.

## O Que É?

`libsml` é uma plataforma completa para quimioinformática moderna que unifica parsing ultra-rápido com algoritmos avançados de teoria de grafos:

### Core Features
- **Header-only**: Zero build system, fácil de integrar (estilo stb)
- **Zero dependências**: C99 puro e `stdlib`
- **Performance Extrema**: parsing para grafo CSR a **até 5.3M mol/s** (12 threads); tokenização SWAR a **17.6M mol/s** em hardware APU 🚀
- **Hardware-Accelerated**: Motor Vulkan (VME) para cálculo de propriedades em GPU
- **Vetorização SWAR**: Parsing via instruções AVX2 (32 caracteres por ciclo)
- **CSR Graph Structure**: Cache-friendly, otimizada para grafos moleculares esparsos
- **Data-Oriented Design**: Structure-of-Arrays, zero-copy parsing

### Molecular Analysis
- **Ring Perception (SSSR)**: 558k moléculas/segundo, anéis simples/fundidos/ponte/spiro
- **Stereochemistry**: Parsing completo de centros tetraédricos (@, @@)
- **Isotopes**: Suporte a [13C], [2H], [15N], [18O]
- **Valence Validation**: 21 testes funcionais, suporte a hipervalentes

### Molecular Properties (ADME) - 5 Chemistry Sprints Completos
- **Hibridização Atômica (sp³,sp²,sp)**: VSEPR Theory, 10/10 testes
- **Estereoquímica CIP (R/S)**: Cahn-Ingold-Prelog rules, 4/4 testes
- **LogP (Lipophilicity)**: Wildman-Crippen com regressão scipy (r²=0.80), 13/13 testes
- **TPSA (Polar Surface Area)**: Ertl algorithm, **r²=0.9455** ChEMBL (7k moléculas), 15/15 testes
- **Lipinski Rule of Five**: Drug-likeness automática (MW, LogP, HBD, HBA), 17/17 testes
- **GPU Computing**: Cálculo de LogP/TPSA/MW delegado à GPU via Vulkan (VME).

### Graph Algorithms (10 Implementados)
- **PageRank Molecular**: Predição de densidade eletrônica e reatividade
- **Betweenness Centrality**: Identificação de linkers em fármacos
- **Degree & Closeness Centrality**: Átomos centrais e periféricos
- **Clustering Coefficients**: Transitividade e coesão local
- **Community Detection (Louvain)**: Fragmentação molecular em módulos
- **Shortest Paths (BFS)**: Diâmetro molecular e distâncias
- **Shannon Entropy**: Diversidade de tipos atômicos
- **Graph Entropy (Dehmer)**: Complexidade topológica
- **Substructure Search**: Busca de padrões moleculares (BFS/DFS)
- **Aromaticity Detection**: Regra de Hückel (4n+2 elétrons π)

### Internationalization & Accessibility
- **Multilíngue**: Mensagens de erro em Inglês, Português e Espanhol
- **Acessível**: Descrições semânticas para leitores de tela (NVDA, JAWS, Orca)
- **16 códigos de erro** estruturados com lookup O(1)

## Performance

`libsml` opera em uma escala de performance ordens de grandeza acima de toolkits tradicionais. Em um benchmark com a base completa do ChEMBL (2.85M moléculas) em um processador AMD Ryzen 5 5500U:

| Estágio (ChEMBL 2.85M, 100% sucesso) | 1 thread | 12 threads |
|--------------------------------------|----------|------------|
| Parse → grafo CSR (sintático)        | 0.81M mol/s | **5.33M mol/s** |
| Parse + validação de valência (default) | 0.63M mol/s | 4.10M mol/s |
| Parse completo (+anéis+aromaticidade) | 0.42M mol/s | 2.78M mol/s |
| Tokenização SWAR (sem grafo/validação) | — | ~17.6M mol/s |
| Scan SIMD de fronteiras              | — | ~106M mol/s |

vs. **RDKit 2025.09.3** (Tox21, single-thread): ~**19×** no parsing sintático (`sanitize=False`) e ~**63×** no pipeline com validação química completa (`sanitize=True`). Números reproduzíveis em [`benchmarks/CANONICAL_RESULTS.md`](benchmarks/CANONICAL_RESULTS.md).

### Por que tão rápido?
1. **Zero-Copy real**: Leitura direta do `mmap` para registradores YMM (AVX2).
2. **Parallel SIMD Pre-scan**: Busca de moléculas a 100M mol/s.
3. **SWAR Tokenization**: Processamento de 32 caracteres SMILES em paralelo por ciclo.
4. **Hardware Fusion**: Parsing no CPU (OpenMP) e cálculo de propriedades na GPU em pipeline assíncrono.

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

### Propriedades Moleculares (ADME)
- **LogP (Coeficiente de Partição)**: Implementação do método Wildman-Crippen (1999)
  - r² = 0.7504 vs. RDKit (n=38 moléculas)
  - MAE = 0.61, p-valor < 10⁻¹¹
- **TPSA (Área de Superfície Polar Topológica)**: Algoritmo de Ertl et al. (2000)
  - **r² = 0.9985 vs. RDKit** (correlação quase perfeita!) ⭐
  - MAE = 0.13 Ų, p-valor < 10⁻⁵²
  - **Inovação**: Distinção entre ésteres e ácidos carboxílicos (100% acurácia)
- **Massa Molecular**: Massas atômicas NIST (2023)
  - r² = 0.9253 vs. RDKit
  - RMSE = 18.39 Da, MAE = 6.50 Da
- **H-Bond Donors/Acceptors**: Contagem de grupos doadores/aceptores
  - HBD: r² = 0.8987 vs. RDKit
  - HBA: r² = 0.9214 vs. RDKit
- **Lipinski Rule of Five**: Validação de drug-likeness
  - Verifica MW ≤ 500, LogP ≤ 5, HBD ≤ 5, HBA ≤ 10
- **Metodologia Científica**: Validação rigorosa seguindo Riniker & Landrum (2013)
  - Dataset público de 38 moléculas (fármacos, aromáticos, alcanos, etc.)
  - RDKit como baseline ("competitive with commercial algorithms")
  - Múltiplas métricas (r², RMSE, MAE, p-valor)
  - Código aberto e reproduzível

### Internacionalização e Acessibilidade
- Mensagens de erro em 3 idiomas (EN, PT-BR, ES)
- Descrições semânticas para leitores de tela
- 16 códigos de erro estruturados
- API multilíngue `smiles_strerror()` e `smiles_describe_structure()`

### Qualidade e Validação Científica
- **238 testes unitários** (21 suites, 100% passing)
- **ChEMBL 36 validation** (n=7,092 moléculas drug-like):
  - **TPSA**: r²=0.9455, RMSE=20.32 Ų, MAE=12.31 Ų
  - **MW**: r²=0.9734, RMSE=33.13 Da, MAE=20.37 Da
  - **HBA/HBD**: r²>0.83 (validação de Lipinski)
  - **Processing**: 1,050 mol/s (~378k molecules/hour)
- **Parsing Performance** (Tox21, n=7,831):
  - **19–63× mais rápido** que RDKit (parse sintático a pipeline com validação completa)
  - **21× mais rápido** que RDKit (parsing puro)
- **SSSR Performance**: 680k mol/s (+51% após otimizações DFS)
- **Zero memory leaks** (valgrind clean)
- **Resultados publication-grade** (metodologia Riniker & Landrum 2013)
- **Documentação abrangente**: Tese de mestrado (106 páginas LaTeX)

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

    // Exemplo 6: Propriedades ADME (Drug Discovery)
    graph = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); // Aspirina
    if (graph) {
        float logp = smiles_calculate_logp(graph);
        float tpsa = smiles_calculate_tpsa(graph);
        float mw = smiles_calculate_molecular_weight(graph);
        int hbd = smiles_count_hbd(graph);
        int hba = smiles_count_hba(graph);
        bool passes_ro5 = smiles_passes_lipinski_ro5(graph);

        printf("Aspirina:\n");
        printf("  LogP: %.2f\n", logp);           // 1.11
        printf("  TPSA: %.2f Ų\n", tpsa);         // 63.60
        printf("  MW: %.2f Da\n", mw);            // 186.21
        printf("  HBD: %d, HBA: %d\n", hbd, hba); // 1, 4
        printf("  Lipinski Ro5: %s\n", passes_ro5 ? "PASS" : "FAIL");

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

Biblioteca header-only (estilo stb), dividida em um core enxuto + três módulos opcionais:

- **`smiles.h`** (core) — parser SMILES → grafo CSR. Para só parsear, **basta copiar este arquivo**.
- **`smiles_algorithms.h`** (opcional) — algoritmos de rede (PageRank, Louvain, betweenness, clustering, shortest paths, canonicalização Morgan).
- **`smiles_properties.h`** (opcional) — descritores físico-químicos (LogP, TPSA, MW, Lipinski, hibridização).
- **`smiles_i18n.h`** (opcional) — internacionalização + acessibilidade.

Cada módulo opcional inclui o `smiles.h` (para os tipos) e é ativado pelo seu próprio guard de implementação:

```c
// Só parsing:
#define SMILES_IMPLEMENTATION
#include "smiles.h"

// Parsing + algoritmos de rede:
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "smiles_algorithms.h"   // já puxa smiles.h
```

Defina cada macro `..._IMPLEMENTATION` em exatamente uma unidade de tradução por programa (convenção stb).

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

## Roadmap

### Phase 1: Core Features (COMPLETE ✓)
- ✅ Parsing SMILES with branches, rings, stereochemistry
- ✅ CSR graph structure with data-oriented design
- ✅ Canonicalization (Morgan algorithm)
- ✅ Internationalization (en, pt-BR, es)
- ✅ Accessibility (screen reader support)
- ✅ Ring perception (SSSR) with BFS (680k mol/s)
- ✅ Isotope parsing and valence validation
- ✅ **5 Chemistry Sprints** (Hibridização, CIP, LogP, TPSA, Lipinski)
- ✅ **10 Graph Algorithms** (PageRank, Betweenness, Clustering, Louvain, etc.)
- ✅ **ChEMBL Validation** (n=2.85M): 100% coverage ⭐

### Phase 2: High-Performance Computing (COMPLETE ✓)
- ✅ **Multi-core (OpenMP)**: parse → CSR at up to 5.3M mol/s (12 threads).
- ✅ **GPU (Vulkan)**: VME operational for parallel molecular properties.
- ✅ **SIMD (AVX2/SWAR)**: SWAR tokenization at ~17.6M mol/s (no graph/validation).
- ✅ **Parallel Scan**: ~106M mol/s IO scanner.

### Phase 3: Intelligence & Global Scale (PLANNED)
- [ ] **GNN Inference (1.58-bit)**: Real-time toxicity prediction using ternary networks.
- [ ] **SIMD Connectivity**: Complete graph extraction at 10M+ mol/s.
- [ ] **100M mol/s Goal**: Pushing the boundaries of modern memory bandwidth.
- [ ] **WebAssembly**: Ultra-fast chemoinformatics in the browser.

### Phase 4: Research & Papers (FUTURE)
- [ ] "libsml: High-Performance SMILES with Drug-Likeness Prediction" (J. Cheminformatics)
- [ ] "Graph Algorithms for Molecular Topology" (J. Chem. Inf. Model.)
- [ ] Benchmark paper vs RDKit/Open Babel (performance + accuracy)

Para roadmap detalhado, veja [TODO.md](TODO.md).

## Documentação

A documentação completa do projeto é mantida no diretório `docs/`.

- [Guia de Início Rápido](docs/pt-BR/getting-started.md)
- [Limitações Conhecidas](docs/pt-BR/guide/limitacoes.md)
- [Acessibilidade e Inclusão](docs/pt-BR/guide/acessibilidade.md)
- [Referência da API](docs/api/reference.md)

## Contribuindo

Contribuições são bem-vindas. Por favor, leia [CONTRIBUTING.md](CONTRIBUTING.md) para diretrizes. O projeto também usa agentes de IA para auxiliar no desenvolvimento, com prompts padronizados em `tools/agents/`.

## Licença

Este projeto é licenciado sob a licença MIT. Veja o arquivo [LICENSE](LICENSE) para mais detalhes.