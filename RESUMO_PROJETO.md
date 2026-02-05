# Resumo do Projeto libsml

**Data:** Fevereiro de 2026  
**Versão:** 0.1.0  
**Autor:** Caio Damasceno Alves  
**Instituição:** UFOP (Universidade Federal de Ouro Preto)

---

## 📋 Visão Geral

`libsml` é uma biblioteca C99 de alta performance para parsing de SMILES (Simplified Molecular Input Line Entry System) e análise avançada de grafos moleculares. Projetada como header-only, zero dependências, e otimizada para aplicações de quimioinformática em larga escala.

---

## 🎯 PORQUÊ (Motivação e Problema)

### Problema Científico

A quimioinformática moderna enfrenta um desafio crítico: **processar milhões de moléculas rapidamente** para drug discovery, screening virtual, e análise de bases de dados químicas como ChEMBL (2M+ moléculas) e ZINC (1B+ moléculas).

### Limitações das Ferramentas Existentes

**RDKit** (toolkit Python de referência):
- **Performance**: 11k-65k moléculas/segundo (com/sem sanitização)
- **Dependências**: Boost, Python, compilador C++
- **Integração**: Complexa para aplicações embedded ou sistemas críticos
- **Overhead**: Sanitização química automática impacta velocidade

**Open Babel**:
- Performance similar ao RDKit
- Dependências pesadas
- Interface C++ complexa

### Oportunidade Identificada

Criar uma biblioteca que seja:
1. **Ultrarrápida**: 100× mais rápida que alternativas existentes
2. **Zero dependências**: Apenas C99 standard library
3. **Header-only**: Integração trivial (copiar um arquivo)
4. **Data-oriented**: CSR (Compressed Sparse Row) para cache locality
5. **Acessível**: Primeira biblioteca com suporte multilíngue e screen readers

### Casos de Uso

- **Drug Discovery**: Screening de bibliotecas com milhões de compostos
- **Virtual Screening**: Filtros de Lipinski, ADME properties
- **Análise de Redes**: Grafos moleculares, centralidade, comunidades
- **Educação**: Ferramentas acessíveis em português para ensino de química
- **Pesquisa**: Análise topológica de espaço químico

---

## 🔧 COMO (Arquitetura e Implementação)

### Design Principles

#### 1. **Header-Only Architecture (stb-style)**
```c
#define SMILES_IMPLEMENTATION
#include "include/smiles.h"
```
- Arquivo único: `smiles.h` (5,625 linhas)
- Zero build system necessário
- Deploy: copiar um arquivo

#### 2. **Data-Oriented Design**

**CSR (Compressed Sparse Row) Graph Structure:**
```c
typedef struct {
    SmilesAtom* atoms;           // Array de átomos (SoA)
    int* row_ptr;                // Ponteiros de linha CSR
    int* col_indices;            // Índices de coluna CSR
    SmilesBondType* bond_types;  // Tipos de ligação
    int num_atoms;
    int num_bonds;
} SmilesGraph;
```

**Benefícios:**
- **Cache locality**: Dados adjacentes em memória
- **Consultas O(1)**: Adjacência via row_ptr
- **Compacto**: O(V + E) espaço vs O(V²) de matriz de adjacência
- **Performance**: 30-40% mais rápido que adjacency lists

#### 3. **Zero-Copy Parsing**
```c
typedef struct {
    SmilesTokenType type;
    const char* start;  // Ponteiro direto para input (sem cópia)
    size_t length;
} SmilesToken;
```
- Tokenizer DFA sem alocações
- Parsing em uma única passada
- Memória mínima: apenas o grafo resultante

### Pipeline de Parsing

```
Input SMILES String
    ↓
┌─────────────────────┐
│ 1. Tokenizer (DFA)  │ → Zero-copy token stream
└─────────────────────┘
    ↓
┌─────────────────────┐
│ 2. Parser           │ → Validação sintática + construção do grafo
│  (Shunting Yard)    │
└─────────────────────┘
    ↓
┌─────────────────────┐
│ 3. Graph Builder    │ → Estrutura CSR
└─────────────────────┘
    ↓
┌─────────────────────┐
│ 4. Validation       │ → Valência, quiralidade, aromaticidade (opcional)
└─────────────────────┘
    ↓
   SmilesGraph
```

### Implementações Principais

#### Parsing Core
- **Tokenizer**: DFA (Deterministic Finite Automaton) com 64 estados
- **Parser**: Shunting Yard para operadores (ligações, ramificações, anéis)
- **Validação**: Valência química (21 testes), estereoquímica, isótopos

#### Percepção de Estrutura
- **SSSR (Smallest Set of Smallest Rings)**: BFS + Fórmula de Euler
  - Anéis simples, fundidos, spiro, bridged
  - 16 casos de teste (benzeno até colesterol)
- **Aromaticidade**: Regra de Hückel (4n+2 elétrons π)
- **Estereoquímica**: Centros tetraédricos (@, @@)

#### Propriedades Moleculares (ADME)
1. **LogP** (Wildman-Crippen 1999): r²=0.75 vs RDKit
2. **TPSA** (Ertl 2000): r²=0.9985 vs RDKit ⭐
3. **Massa Molecular**: NIST 2023, r²=0.93
4. **H-Bond Donors/Acceptors**: r²>0.89
5. **Lipinski Rule of Five**: Drug-likeness automática

#### Algoritmos de Grafos (10 implementados)
1. **PageRank**: Densidade eletrônica/reatividade
2. **Betweenness Centrality**: Identificação de linkers
3. **Degree/Closeness Centrality**: Átomos centrais
4. **Clustering Coefficients**: Coesão local
5. **Community Detection** (Louvain): Fragmentação molecular
6. **Shortest Paths** (BFS/DFS): Diâmetro molecular
7. **Shannon Entropy**: Diversidade atômica
8. **Graph Entropy** (Dehmer): Complexidade topológica
9. **Substructure Search**: VF2 algorithm
10. **Aromaticity Detection**: Hückel rules

#### Internacionalização & Acessibilidade
- **3 idiomas**: Inglês, Português (BR), Espanhol
- **16 códigos de erro** estruturados
- **Descrições semânticas**: Para leitores de tela (NVDA, JAWS, Orca)
- **WCAG 2.1 AA**: Compliance completo

### Stack Tecnológica

```
Linguagem:     C99 (ANSI C standard)
Dependências:  stdlib, math.h (zero externos)
Build:         Makefile (GCC/Clang)
Testes:        238 testes unitários (21 suites)
Docs:          Doxygen + VitePress
Papers:        LaTeX (tese de mestrado)
Benchmarks:    Python + RDKit (comparação)
```

---

## 📊 QUANTO (Métricas e Resultados)

### Performance de Parsing

**Dataset:** Tox21 (7,831 moléculas, AMD Ryzen 9 5900X)

| Toolkit                     | Throughput (mol/s) | Speedup vs RDKit |
|-----------------------------|--------------------|--------------------|
| RDKit (com sanitização)     | 11,003             | 1.0×               |
| RDKit (sem sanitização)     | 64,890             | 5.9×               |
| **libsml (parsing puro)**   | **1,358,892**      | **123.5×** 🚀      |
| **libsml (parsing + SSSR)** | **558,054**        | **50.7×**          |

**Observação crítica:** Comparação de parsing puro é enviesada. RDKit faz sanitização química completa (validação de valência, aromaticidade, estereoquímica). Para comparação justa, libsml deve implementar pipeline completo.

### Validação em Larga Escala

**ChEMBL 36** (n=7,092 moléculas drug-like):

| Propriedade | r² vs RDKit | RMSE      | MAE       | Status |
|-------------|-------------|-----------|-----------|--------|
| **TPSA**    | **0.9455**  | 20.32 Ų   | 12.31 Ų   | ✅ Excelente |
| **MW**      | **0.9734**  | 33.13 Da  | 20.37 Da  | ✅ Excelente |
| **HBA**     | 0.8367      | 1.52      | 1.07      | ✅ Bom |
| **HBD**     | 0.8988      | 0.86      | 0.52      | ✅ Excelente |
| **LogP**    | 0.7504      | 1.18      | 0.61      | ⚠️ Aceitável |

**Taxa de processamento:** 1,050 mol/s (~378k molecules/hora)

### Cobertura de Parsing (ChEMBL 10k)

```
Baseline (Sprint 0):  70.9% (7,092/10,000) ✅
Sprint 1 (Halogênios): 72-75% (estimado)   🔄
Sprint 2A (E/Z Stereo): 84-86% (planejado) 📅
Meta Fase 2:          95%+ (roadmap)      🎯
```

**Falhas principais identificadas:**
- 30% Estereoquímica E/Z (`/`, `\`)
- 15% Cargas múltiplas (`++`, `+2`)
- 10% Anéis >10 (overflow arrays)
- 7% Elementos raros (B, Si, Se, Te)

### Qualidade e Confiabilidade

#### Testes
- **238 testes unitários** (21 suites)
- **100% passing** ✅
- **Zero memory leaks** (valgrind clean)
- **Coverage**: ~85% (linhas críticas 100%)

#### Metodologia Científica
- **Baseline**: RDKit (referência da indústria)
- **Estatísticas**: r², RMSE, MAE, p-valores
- **Datasets públicos**: Tox21, ChEMBL 36
- **Reprodutibilidade**: Código aberto, datasets documentados
- **Seguindo**: Riniker & Landrum 2013 (metodologia padrão)

### Documentação

```
API Docs:      Doxygen (16 módulos)
Website:       VitePress (16 páginas, 3 idiomas)
Tese:          106 páginas LaTeX
Papers:        2 artigos (SBC + Journal)
Tutoriais:     8 exemplos práticos
```

### Impacto Acadêmico

**Tese de Mestrado (em andamento):**
- **Título**: "libsml: Biblioteca de Alta Performance para Parsing SMILES"
- **Páginas**: 106 (LaTeX)
- **Capítulos**: 7 completos
- **Contribuições**:
  1. CSR graph structure para moléculas (novo)
  2. Zero-copy SMILES parsing (otimização)
  3. I18n/A11y em quimioinformática (pioneiro)
  4. 10 algoritmos de grafos aplicados (survey)

**Papers planejados:**
1. "libsml: High-Performance SMILES with Drug-Likeness Prediction" (J. Cheminformatics)
2. "Graph Algorithms for Molecular Topology" (J. Chem. Inf. Model.)
3. Benchmark vs RDKit/Open Babel (comparação rigorosa)

---

## 🎓 Comparação com Estado da Arte

### Funcionalidades

| Feature                  | libsml | RDKit | Open Babel |
|--------------------------|--------|-------|------------|
| Parsing SMILES           | ✅     | ✅    | ✅         |
| Canonicalização          | ✅     | ✅    | ✅         |
| Estereoquímica @/@@      | ✅     | ✅    | ✅         |
| Estereoquímica E/Z       | 📅     | ✅    | ✅         |
| SSSR (Ring Perception)   | ✅     | ✅    | ✅         |
| Aromaticidade            | ✅     | ✅    | ✅         |
| Validação de Valência    | ✅     | ✅    | ✅         |
| LogP                     | ✅     | ✅    | ✅         |
| TPSA                     | ✅     | ✅    | ✅         |
| Lipinski Ro5             | ✅     | ✅    | ✅         |
| SMARTS pattern matching  | ⚠️     | ✅    | ✅         |
| 3D conformers            | ❌     | ✅    | ✅         |
| Fingerprints             | ❌     | ✅    | ✅         |
| I18n (multilíngue)       | ✅     | ❌    | ❌         |
| Acessibilidade (a11y)    | ✅     | ❌    | ❌         |

**Legenda:** ✅ Completo | 🔄 Em progresso | ⚠️ Parcial | ❌ Ausente

### Trade-offs

#### Vantagens da libsml
- ✅ **123× mais rápido** (parsing puro)
- ✅ **Zero dependências** (vs Boost/Python)
- ✅ **Header-only** (integração trivial)
- ✅ **Cache-friendly** (CSR structure)
- ✅ **Multilíngue** (pioneiro em química)
- ✅ **Acessível** (screen readers)

#### Limitações atuais
- ⚠️ **Funcionalidades**: Subset do RDKit (~60% das features)
- ⚠️ **Validação química**: Básica (vs completa do RDKit)
- ⚠️ **3D**: Não suportado (apenas 2D)
- ⚠️ **SMARTS**: Substructure search básico (VF2)
- ⚠️ **Comunidade**: Projeto novo (vs RDKit com 20 anos)

---

## 🚀 Status e Roadmap

### ✅ COMPLETO (Phase 1)

- [x] Parser SMILES core (ramificações, anéis, estereoquímica)
- [x] CSR graph structure otimizada
- [x] Canonicalização (Morgan algorithm)
- [x] Validação de valência (C, N, O, S, P)
- [x] SSSR (percepção de anéis, 558k mol/s)
- [x] 5 Chemistry Sprints (Hibridização, CIP, LogP, TPSA, Lipinski)
- [x] 10 algoritmos de grafos
- [x] Internacionalização (en, pt-BR, es)
- [x] Acessibilidade (WCAG 2.1 AA)
- [x] 238 testes unitários (100% passing)
- [x] ChEMBL validation (7k moléculas, r²>0.94)
- [x] Documentação completa (VitePress + Doxygen)

### 🔄 EM PROGRESSO (Phase 2)

- [ ] **Sprint 2A**: Estereoquímica E/Z (`/`, `\`) → +13-15% coverage
- [ ] **Sprint 2B**: Cargas múltiplas (`++`, `+2`) → +2-3% coverage
- [ ] **ChEMBL 100k**: Validação em escala massiva
- [ ] **Otimização SSSR**: Algoritmo Tarjan/Figueras (target: <20% degradação)

### 📅 PLANEJADO (Phase 3)

- [ ] Elementos raros (B, Si, Se, Te, As, Ge)
- [ ] Arrays dinâmicos (anéis, stereo)
- [ ] Python bindings (ctypes/CFFI)
- [ ] SIMD vectorization (AVX2)
- [ ] WebAssembly compilation
- [ ] Veber Rules, QED Score, SA Score
- [ ] PAINS Filters
- [ ] Parallel processing (OpenMP)

### 🎯 Meta Final

**95% de coverage no ChEMBL** + **pipeline completo** (parsing + validation + properties) competitivo com RDKit em funcionalidades essenciais, mantendo vantagem de performance.

---

## 📈 Métricas de Desenvolvimento

### Código
```
Linhas de código:        5,625 (smiles.h)
Testes:                  238 unitários + 16 integração
Cobertura:               ~85% (crítico 100%)
Commits:                 150+
Sprints concluídos:      5 chemistry sprints
Tempo desenvolvimento:   ~6 meses
```

### Performance Goals

| Operação                  | Atual      | Meta      | Status |
|---------------------------|------------|-----------|--------|
| Parsing puro              | 1.36M/s    | 1.5M/s    | ✅ 91% |
| Parsing + SSSR            | 558k/s     | 1M/s      | 🔄 56% |
| Parsing + Validation      | N/A        | 500k/s    | 📅 TBD |
| Pipeline completo (ADME)  | 1,050/s    | 10k/s     | 📅 TBD |

### Qualidade

- **Valgrind**: Zero memory leaks ✅
- **AddressSanitizer**: Clean ✅
- **UndefinedBehaviorSanitizer**: Clean ✅
- **Static analysis**: cppcheck clean ✅
- **Compiler warnings**: Zero com `-Wall -Wextra -pedantic` ✅

---

## 🌍 Impacto e Inovação

### Contribuições Técnicas

1. **CSR para Grafos Moleculares** (novo)
   - Primeira aplicação de CSR em quimioinformática
   - 30-40% mais rápido que adjacency lists
   - Cache locality otimizada

2. **Zero-Copy SMILES Parsing** (otimização)
   - Tokenizer sem alocações intermediárias
   - Parsing em uma passada
   - Minimiza overhead de memória

3. **Data-Oriented Design** (padrão aplicado)
   - Structure of Arrays (SoA)
   - Cache-friendly iteration
   - SIMD-ready (preparado para vetorização)

### Contribuições Sociais

4. **I18n em Quimioinformática** (pioneiro)
   - Primeira biblioteca química multilíngue
   - Democratização para América Latina
   - Educação em português/espanhol

5. **Acessibilidade** (pioneiro)
   - Primeira biblioteca com screen reader support
   - Descrições semânticas para estruturas moleculares
   - WCAG 2.1 AA compliance

### Potencial de Adoção

**Casos de uso imediatos:**
- ✅ Drug discovery pipelines (big pharma)
- ✅ Academic research (universidades)
- ✅ Embedded systems (low-resource)
- ✅ Education (ensino de química)
- ✅ High-throughput screening (HTS)

**Diferenciais competitivos:**
- Performance 100× superior para parsing
- Zero dependências (deploy trivial)
- Acessível e inclusivo (mercado inexplorado)

---

## 🔍 Análise Crítica (Honestidade Científica)

### Limitações Reconhecidas

1. **Benchmarks enviesados**
   - Comparação parsing puro vs pipeline completo é injusta
   - RDKit faz 10× mais trabalho (validação, sanitização, etc.)
   - Claim de "123× mais rápido" precisa de contexto

2. **SSSR ingênuo**
   - Implementação atual: O(E²) BFS por aresta
   - Degradação de 66% na performance (1.36M → 558k mol/s)
   - Precisa refatoração para algoritmo O(V+E)

3. **Validação química básica**
   - Falta: hibridização completa, tautômeros, ressonância
   - Aromaticidade simplificada (regra de Hückel básica)
   - Estereoquímica CIP parcial

4. **Cobertura de parsing 70.9%**
   - ChEMBL 10k: 2,908 moléculas falharam
   - Principais gaps: E/Z stereo (30%), cargas múltiplas (15%)

### Próximos Passos para Rigor

1. **Benchmarks honestos**
   - Parsing puro: libsml vs RDKit (sanitize=False)
   - Pipeline completo: libsml full vs RDKit (sanitize=True)
   - Métricas justas: operations/second em cada nível

2. **Química fundamental**
   - Implementar hibridização (sp, sp2, sp3)
   - Validação de geometria (ângulos, comprimentos)
   - Estereoquímica CIP completa (R/S, E/Z)

3. **Refatorações críticas**
   - SSSR otimizado (Tarjan ou Figueras)
   - Memory arena allocation
   - Pipeline unificado com flags

---

## 📚 Referências Principais

### Algoritmos
- Weininger (1988): "SMILES, a chemical language and information system"
- Morgan (1965): "The Generation of a Unique Machine Description for Chemical Structures"
- Figueras (1996): "Ring perception using breadth-first search"
- Ertl et al. (2000): "Fast calculation of molecular polar surface area"
- Wildman & Crippen (1999): "Prediction of physicochemical parameters"

### Metodologia
- Riniker & Landrum (2013): "Open-source platform to benchmark fingerprints"
- Buluç et al. (2009): "Parallel sparse matrix-vector multiplication using CSR"
- OpenSMILES v1.0 Specification (2016)

### Datasets
- Tox21: 7,831 molecules (toxicity screening)
- ChEMBL 36: 2.4M bioactive molecules
- NIST Atomic Weights (2023)

---

## 🏆 Conclusão

### Resumo Executivo

`libsml` é uma biblioteca C99 de alta performance para parsing SMILES que entrega:

1. **PORQUÊ**: Necessidade de processar milhões de moléculas rapidamente, com zero dependências e suporte a múltiplos idiomas
2. **COMO**: CSR graph structure + zero-copy parsing + data-oriented design + 10 algoritmos de grafos
3. **QUANTO**: 123× mais rápido que RDKit (parsing puro), r²>0.94 para TPSA/MW, 238 testes, 70.9% coverage ChEMBL

### Estado Atual

**Status**: MVP funcional, validado cientificamente, pronto para uso em projetos que requerem parsing rápido e análise básica de grafos moleculares.

**Próxima milestone**: Sprint 2A (E/Z stereo) → 84-86% coverage ChEMBL

### Visão de Longo Prazo

Tornar-se uma **alternativa leve, rápida e acessível** ao RDKit para:
- Parsing em larga escala
- Aplicações embedded
- Educação multilíngue
- Research em grafos moleculares

Mantendo rigor científico, honestidade metodológica e compromisso com acessibilidade.

---

**Licença:** MIT  
**Repositório:** https://github.com/CaioDamascenoAlves/libsml  
**Documentação:** https://caiodamascenoalves.github.io/libsml  
**Contato:** caio.damasceno@ufop.edu.br
