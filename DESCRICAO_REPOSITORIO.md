# Descrição do Repositório libsml

## O Que É Este Repositório?

**libsml** é uma biblioteca C99 de alta performance para parsing e análise de moléculas químicas representadas em notação SMILES (Simplified Molecular Input Line Entry System). Trata-se de uma implementação header-only (arquivo único) com zero dependências externas, projetada para aplicações de quimioinformática que exigem máxima velocidade e eficiência de memória.

### Características Técnicas Principais

- **Header-only library**: Todo o código está em um único arquivo (`include/smiles.h`), estilo stb
- **Zero dependências**: Usa apenas C99 padrão e `stdlib`
- **Performance extrema**: 1.358.892 moléculas/segundo em parsing puro (123× mais rápido que RDKit)
- **CSR Graph Structure**: Compressed Sparse Row para representação eficiente de grafos moleculares
- **Data-Oriented Design**: Structure of Arrays (SoA) para otimização de cache

## Como Este Repositório Funciona?

O repositório está organizado em três domínios principais:

### 1. Biblioteca C (Core)

**Localização**: `include/smiles.h`

**Pipeline de Processamento**:
```
Input SMILES String
    ↓
Tokenizer (DFA) → Fluxo de tokens zero-copy
    ↓
Parser (Shunting Yard) → Validação sintática e construção do grafo
    ↓
Graph Builder → Estrutura CSR
    ↓
SmilesGraph (imutável)
```

**Componentes Implementados**:

1. **Tokenizer**: Analisador léxico que reconhece átomos orgânicos/bracketed, ligações, anéis e ramificações
2. **Parser**: Implementa algoritmo Shunting Yard para análise sintática
3. **Graph Builder**: Constrói representação CSR (Compressed Sparse Row) do grafo molecular
4. **Canonicalization**: Algoritmo de Morgan estendido para gerar SMILES canônicos
5. **Ring Perception (SSSR)**: Detecção de anéis usando BFS com fórmula de Euler (558k mol/s)
6. **Stereochemistry**: Suporte completo para quiralidade tetraédrica (@, @@) e geometria E/Z
7. **Valence Validation**: Validação de valência química para 21 tipos de átomos

**Propriedades Moleculares (ADME)**:
- **LogP** (Wildman-Crippen): Coeficiente de partição octanol/água (r²=0.80)
- **TPSA** (Ertl): Área de superfície polar topológica (r²=0.9455 vs ChEMBL)
- **Molecular Weight**: Massas atômicas NIST 2023
- **H-Bond Donors/Acceptors**: Contagem de grupos doadores/aceitadores
- **Lipinski Rule of Five**: Validação automatizada de drug-likeness
- **Hibridização Atômica**: sp³, sp², sp (VSEPR Theory)
- **CIP Stereochemistry**: Regras de Cahn-Ingold-Prelog (R/S)

**Algoritmos de Grafos (10 implementados)**:
- PageRank Molecular
- Betweenness Centrality
- Degree & Closeness Centrality
- Clustering Coefficients
- Community Detection (Louvain)
- Shortest Paths (BFS)
- Shannon Entropy
- Graph Entropy (Dehmer)
- Substructure Search
- Aromaticity Detection (Hückel)

**Internacionalização & Acessibilidade**:
- Mensagens de erro em 3 idiomas (EN, PT-BR, ES)
- Descrições semânticas para leitores de tela (NVDA, JAWS, Orca)
- 16 códigos de erro estruturados com lookup O(1)

### 2. Testes e Validação

**Localização**: `tests/unit/`

- **238 testes unitários** organizados em 21 suites
- Cobertura: parsing, estereoquímica, validação de valência, i18n, SSSR, algoritmos de grafos
- **Validação científica**: ChEMBL 36 (7.092 moléculas drug-like)
  - TPSA: r²=0.9455, RMSE=20.32 Ų
  - MW: r²=0.9734, RMSE=33.13 Da
- **Zero memory leaks** (validado com Valgrind)

### 3. Benchmarks

**Localização**: `benchmarks/`

- **Tox21 dataset**: 7.831 moléculas, 123× speedup vs RDKit (com sanitização)
- **ChEMBL benchmarks**: 10k, 100k e full druglike dataset
- Pipeline Python para comparação direta com RDKit
- Métricas: throughput (mol/s), coverage (%), latência

### 4. Documentação Técnica

**Localização**: `docs/`

- **VitePress site**: Documentação interativa multilíngue
- **Doxygen API**: Gerada automaticamente do código-fonte
- Guias de quickstart, exemplos, arquitetura

### 5. Pesquisa Acadêmica

**Localização**: `papers/`

- **SBC Article**: Artigo para conferência (14 páginas)
- **Thesis**: Trabalho de conclusão de curso (TCC) em LaTeX (106 páginas)
- Bibliografia ABNT com 40+ referências
- Metodologia científica rigorosa (Riniker & Landrum 2013)

### Estrutura de Dados CSR (Compressed Sparse Row)

O grafo molecular é representado usando CSR, formato padrão para grafos esparsos:

```c
typedef struct {
    SmilesAtom* atoms;          // Array de dados atômicos
    int* row_ptr;               // Ponteiros CSR (tamanho: num_atoms + 1)
    int* col_indices;           // Índices CSR (tamanho: num_edges)
    SmilesBondType* bond_types; // Tipo de cada ligação
    int num_atoms;
    int num_bonds;
} SmilesGraph;
```

**Vantagens do CSR**:
- Consultas de adjacência em O(1)
- Iteração cache-friendly
- Espaço O(V + E) vs O(V²) de matriz de adjacência
- Ideal para grafos moleculares esparsos (poucos vizinhos por átomo)

## Por Que Este Repositório Existe?

### Motivação Científica

1. **Performance**: Toolkits existentes (RDKit, Open Babel) priorizam features sobre velocidade. Para aplicações de triagem virtual em larga escala (milhões de moléculas), a performance é crítica.

2. **Simplicidade de Integração**: Bibliotecas header-only eliminam complexidade de build systems, permitindo integração trivial em qualquer projeto C/C++.

3. **Democratização**: Primeira biblioteca química com suporte multilíngue (PT-BR, ES) e acessibilidade para pessoas com deficiência visual, promovendo inclusão na ciência.

4. **Pesquisa Acadêmica**: Contexto de trabalho de conclusão de curso (TCC) explorando otimizações de baixo nível para quimioinformática.

### Casos de Uso

1. **Drug Discovery**: Filtros Lipinski, cálculo de propriedades ADME (LogP, TPSA)
2. **Virtual Screening**: Processamento de milhões de moléculas para identificar candidatos a fármacos
3. **Análise Topológica**: Algoritmos de grafos para entender estrutura molecular
4. **Educação**: Ferramenta acessível para ensino de química computacional em português
5. **Embedding em Sistemas**: Zero dependências facilita uso em ambientes restritos

### Diferencial vs Concorrentes

| Característica          | libsml          | RDKit          | Open Babel     |
|-------------------------|-----------------|----------------|----------------|
| Linguagem               | C99             | C++/Python     | C++            |
| Dependências            | 0               | Boost, Python  | Multiple       |
| Parsing (mol/s)         | 1.358.892       | 11.003*        | ~5.000**       |
| Header-only             | ✓               | ✗              | ✗              |
| Multilíngue             | ✓ (3 idiomas)   | ✗              | ✗              |
| Acessibilidade          | ✓ (screen readers) | ✗           | ✗              |

*RDKit com sanitização completa  
**Estimativa baseada em benchmarks publicados

### Contexto Acadêmico

O projeto integra três outputs acadêmicos:

1. **Implementação**: Biblioteca C production-ready
2. **Documentação**: Site técnico com tutoriais e API reference
3. **Publicação**: Papers científicos validando metodologia e resultados

Metodologia segue padrões de Riniker & Landrum (2013) para validação de algoritmos quimioinformáticos:
- Dataset público (ChEMBL)
- Baseline estabelecido (RDKit)
- Múltiplas métricas (r², RMSE, MAE, p-valor)
- Código aberto e reproduzível

## Comandos Essenciais

### Build e Testes
```bash
make test          # Roda 238 testes unitários
make memcheck      # Valgrind para detecção de leaks
make coverage      # Relatório de cobertura de código
```

### Benchmarks
```bash
make bench-tox21           # Benchmark Tox21 (7.831 moléculas)
make bench-chembl-10k      # ChEMBL 10k validation
make bench-all-python      # Pipeline unificado vs RDKit
```

### Documentação
```bash
make docs-api      # Gera API docs (Doxygen)
make docs-site     # Build site VitePress
```

### Papers Acadêmicos
```bash
make papers-sbc    # Compila artigo SBC (LaTeX)
make papers-thesis # Compila TCC (LaTeX)
```

## Arquitetura de Código

### Design Patterns Aplicados

1. **Zero-Copy Parsing**: Tokenizer usa ponteiros para string de entrada, sem cópias
2. **Data-Oriented Design**: SoA separa dados quentes (tipos) de frios (metadados)
3. **Arena Allocation**: (planejado) Cleanup O(1) de todas as alocações
4. **Immutable Graphs**: SmilesGraph é read-only após construção

### Princípios de Otimização

1. **Cache Locality**: CSR maximiza hits no L1/L2 cache
2. **Branch Prediction**: Hot paths minimizam branches condicionais
3. **SIMD-Ready**: Estruturas preparadas para vetorização (planejado)
4. **Memory Layout**: Alinhamento de estruturas para evitar false sharing

## Status Atual e Roadmap

### Phase 1: Core Features (COMPLETO ✓)
- ✅ Parsing completo (átomos, ligações, anéis, ramificações)
- ✅ CSR graph structure
- ✅ Canonicalização (Morgan)
- ✅ I18n (EN, PT-BR, ES)
- ✅ Acessibilidade (screen readers)
- ✅ SSSR (680k mol/s)
- ✅ 5 Chemistry Sprints (Hibridização, CIP, LogP, TPSA, Lipinski)
- ✅ 10 Graph Algorithms
- ✅ ChEMBL Validation (n=7.092)

### Phase 2: Large-Scale Validation (EM PROGRESSO)
- ✅ ChEMBL 10k validation (70.9% success rate)
- ✅ Performance optimization (32× speedup)
- ⬜ ChEMBL 100k validation
- ⬜ Parser extension (elementos raros: Se, As, Te, Ge)
- ⬜ Python bindings
- ⬜ Parallel processing (OpenMP)

### Phase 3: Advanced Features (PLANEJADO)
- ⬜ Veber Rules, QED Score, SA Score
- ⬜ PAINS Filters
- ⬜ SMARTS pattern matching (Ullmann)
- ⬜ SIMD vectorization (AVX2)
- ⬜ WebAssembly compilation

## Conclusão

**libsml** é uma biblioteca de quimioinformática de alta performance que combina:
- **Velocidade**: 123× mais rápido que RDKit em parsing
- **Simplicidade**: Header-only, zero dependências
- **Inclusão**: Primeira biblioteca química multilíngue e acessível
- **Rigor Científico**: Validação em larga escala com ChEMBL (r²>0.94)

O repositório serve tanto como ferramenta prática para desenvolvimento de software quanto como contribuição acadêmica na interseção entre sistemas de baixo nível e quimioinformática.
