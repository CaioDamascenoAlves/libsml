# TODO - libsml Roadmap 🎯

> **Última atualização**: 8 de dezembro de 2025  
> **Baseado em**: Análise técnica crítica (ver `docs/TECHNICAL_ANALYSIS.md`)

---

## 🚨 PRIORIDADE 1 - BLOQUEANTES (2 semanas)

**Status atual**: Código é esqueleto (~270 LoC). Parser não funciona para SMILES reais.

### 🔴 Critical Path

- [ ] **DFA Tokenizer** (3 dias)
  - [ ] Tabela de transição `state × char → state`
  - [ ] Átomos orgânicos (C, N, O, S, P)
  - [ ] Multi-char elements (`Cl`, `Br`, `[nH]`, `[C@@H]`)
  - [ ] Tokens: ATOM, BRACKET, AROMATIC, BRANCH, RING, BOND
  - [ ] Zero-copy (retornar enums + offsets, não strings)
  
- [ ] **Recursive Descent Parser** (5 dias)
  - [ ] Gramática LL(1): `molecule := chain`, `chain := atom (bond atom | branch)*`
  - [ ] Ligações implícitas (single) e explícitas (`=`, `#`, `:`)
  - [ ] Branches com parênteses `()` - empilhar estados
  - [ ] Ring closures (1-9, %10-%99) - hash table de pendências
  - [ ] Popular CSR **diretamente** (counting sort de graus)
  
- [ ] **CSR Population** (2 dias)
  - [ ] First pass: contar graus atômicos → `row_ptr`
  - [ ] Prefix sum: transformar contagens em offsets
  - [ ] Second pass: inserir arestas em `col_indices`, `bond_types`
  - [ ] Validação: grafo tem arestas bidirecionais corretas

- [ ] **Integration Tests** (2 dias)
  - [ ] Tox21 subset (100 moléculas) → `tests/data/tox21_subset.smi`
  - [ ] CI com valgrind: `make test-integration` - zero segfaults
  - [ ] Assert: todas as 100 moléculas parseadas sem erro
  - [ ] Benchmark inicial: throughput em mol/s (baseline para otimização)

**Deliverable**: Parser funcional para SMILES básicos (sem estereoquímica).

---

## ⚡ PRIORIDADE 2 - VALIDAÇÃO (1 mês)

### Benchmark Rigoroso

- [ ] **Dataset QM9 (134k moléculas)**
  - [ ] Download: `wget https://figshare.com/qm9.tar.gz`
  - [ ] Parser: extrair SMILES do arquivo SDF
  - [ ] Benchmark: throughput (mol/s/core)
  - [ ] Latência: P50, P99, P99.9
  - [ ] Comparação: libsml vs RDKit (mesmo hardware, flags -O3)
  
- [ ] **Memory Profiling**
  - [ ] RSS peak durante parsing de ZINC (10M)
  - [ ] Bytes/molécula avg (target: <100 bytes)
  - [ ] Cache misses: `perf stat -e cache-misses,cache-references`
  
- [ ] **Robustez**
  - [ ] Fuzzing: AFL++ com corpus de 1000 SMILES válidos
  - [ ] Invalid inputs: strings vazias, UTF-8, caracteres especiais
  - [ ] Error reporting: mensagens claras (linha + coluna)

### Documentação de Limitações

- [ ] **Criar `LIMITATIONS.md`**
  - [ ] ❌ Estereoquímica não suportada v0.1 (@, @@, /, \)
  - [ ] ❌ Reações não suportadas (>>)
  - [ ] ⚠️ Validação química básica (valência simples apenas)
  - [ ] ✅ SMILES canônico de **leitura** (parsing)
  - [ ] ❌ SMILES canônico de **escrita** (futuro)
  - [ ] ❌ Ring perception (SSSR) - futuro
  - [ ] ❌ Aromaticity perception - futuro

- [ ] **Atualizar papers com riscos identificados**
  - [ ] Seção "Limitations" no artigo SBC
  - [ ] Seção "Future Work" na tese
  - [ ] Tabela comparativa: libsml vs RDKit (features vs performance)

**Deliverable**: Benchmark reprodutível + documentação honesta.

---

## 🎯 PRIORIDADE 3 - FEATURES AVANÇADAS (3 meses)

### SMILES Completo
- [ ] **Aromáticos**
  - [ ] Lowercase atoms (c, n, o)
  - [ ] Flag `IS_AROMATIC` em AtomData
  - [ ] Kekulização (Perfect Matching)
  
- [ ] **Estereoquímica**
  - [ ] Tetraédrica (`@`, `@@`)
  - [ ] Geométrica (`/`, `\`)
  - [ ] Alênica, octaédrica (futuro)
  
- [ ] **Hidrogênios Implícitos**
  - [ ] Tabela de valência (C=4, N=3, O=2)
  - [ ] Cálculo baseado em aromaticidade
  - [ ] Suporte a `[nH]`, `[CH3]`

### Algoritmos de Quimioinformática
- [ ] **Ring Perception (SSSR)**
  - [ ] BFS-based cycle detection
  - [ ] Validação via Euler ($R = E - V + 1$)
  - [ ] Cache de resultados
  
- [ ] **Aromaticity Detection**
  - [ ] Regra de Hückel ($4n + 2$ elétrons $\pi$)
  - [ ] Tabela de contribuição eletrônica
  - [ ] Planaridade (heurística rápida)
  
- [ ] **Canonicalization**
  - [ ] Morgan algorithm básico
  - [ ] Tie-breaking para grafos simétricos
  - [ ] Gerar SMILES canônico de output

### Performance
- [ ] **Benchmarks**
  - [ ] Throughput: Target > 1M mol/s/core
  - [ ] Memory: < 100 bytes por molécula pequena
  - [ ] Latência: < 1 μs para benzeno
  
- [ ] **Comparação vs RDKit**
  - [ ] Dataset: ChEMBL full (2M+ compostos)
  - [ ] Métricas: tempo, memória, cache misses
  - [ ] Profiling: perf, Valgrind Cachegrind
  
- [ ] **Otimizações**
  - [ ] SIMD para operações em batch
  - [ ] Prefetch hints
  - [ ] Branch prediction hints

---

## 📚 Fase 3 - Academia

### Artigo SBC (14 páginas)
- [ ] **Estrutura LaTeX**
  - [x] Template SBC configurado
  - [x] Bibliografia centralizada (references.bib)
  - [x] Seção Related Work escrita
  - [ ] Introdução e motivação
  - [ ] Metodologia (algoritmos + estruturas)
  - [ ] Experimentos e resultados
  - [ ] Discussão e trabalhos futuros
  
- [ ] **Figuras e Tabelas**
  - [ ] Diagrama FSM do tokenizer
  - [ ] Comparação CSR vs Adjacency List
  - [ ] Gráficos de benchmark
  - [ ] Tabela de footprint de memória
  
- [ ] **Submissão**
  - [ ] Escolher conferência (SBBD, ENIA, etc.)
  - [ ] Review interno (orientador)
  - [ ] Submeter via EasyChair

### Tese/Monografia
- [ ] **Capítulos**
  - [ ] Introdução
  - [x] Revisão de Literatura (completa!)
  - [ ] Fundamentação Teórica
    - [ ] Teoria de Grafos
    - [ ] Linguagens Formais
    - [ ] Complexidade Algorítmica
  - [ ] Metodologia
    - [ ] Design do Parser
    - [ ] Estruturas de Dados CSR
    - [ ] Algoritmos Implementados
  - [ ] Implementação
    - [ ] Arquitetura libsml
    - [ ] Decisões de Design
    - [ ] Desafios Técnicos
  - [ ] Experimentos
    - [ ] Setup experimental
    - [ ] Benchmarks
    - [ ] Análise estatística
  - [ ] Resultados e Discussão
  - [ ] Conclusão e Trabalhos Futuros
  
- [ ] **Apêndices**
  - [ ] Código-fonte comentado
  - [ ] Resultados brutos (CSV)
  - [ ] Provas de corretude (se houver)

---

## 🔮 Fase 4 - Futuro

### Hipergrafos
- [ ] **Representação Multi-Centro**
  - [ ] Estrutura `HyperEdge` (conecta N átomos)
  - [ ] Suporte a sistemas $\pi$ delocalizados
  - [ ] Grafos de reação (Reagentes → Produtos)
  
- [ ] **Algoritmos em Hipergrafos**
  - [ ] Traversals generalizados
  - [ ] Matching em hipergrafos
  - [ ] Minimização de hipergrafos

### Extensões de Linguagem
- [ ] **SMARTS** (pattern matching)
  - [ ] Subgraph isomorphism
  - [ ] Wildcards e queries
  
- [ ] **SMIRKS** (transformações químicas)
  - [ ] Regras de reação
  - [ ] Síntese retrosintética

### Bindings para Outras Linguagens
- [ ] **Python** (ctypes/CFFI)
  - [ ] Wrapper fino sobre C
  - [ ] Integração com NumPy
  
- [ ] **Rust** (unsafe extern)
  - [ ] Zero-cost abstraction
  - [ ] Ownership semântica
  
- [ ] **JavaScript/WASM**
  - [ ] Compilar para WebAssembly
  - [ ] API JavaScript idiomática

### GUI e Visualização
- [ ] **Raylib** (opcional)
  - [ ] Desenho 2D de moléculas
  - [ ] Editor interativo
  - [ ] Export para PNG/SVG

### Machine Learning Integration
- [ ] **Molecular Fingerprints**
  - [ ] Morgan fingerprints
  - [ ] ECFP (Extended Connectivity)
  
- [ ] **Graph Embeddings**
  - [ ] Export para formato GNN-ready
  - [ ] Integração com PyTorch Geometric

---

## 📊 Gaps Identificados (da SLR)

### Problemas a Resolver
1. ✅ **Biblioteca C Pura**: libsml será ANSI C/C99
2. ✅ **Zero Dependências**: Single-header, sem Boost/Eigen
3. ✅ **Embedded-Ready**: Arena allocation, no-malloc mode
4. ⏳ **Performance Extrema**: Target > 1M mol/s (a validar)
5. ⏳ **Footprint Mínimo**: < 100 bytes/molécula (a otimizar)

### Insights Aplicados
- **CSR > Adjacency List**: Confirmado por benchmarks (Buluç 2009)
- **Shunting Yard > Recursive Descent**: Evita stack overflow
- **Zero-Copy Tokenizer**: Filosofia stb libraries
- **Arena Allocation**: Padrão em game engines, aplicável aqui
- **Hot/Cold Data Split**: Cache locality crítica

---

## 🎯 Milestone Atual

**Status**: MVP em desenvolvimento  
**Próxima entrega**: Parser básico funcional (CCO, CC(C)C)  
**Deadline**: 15 de dezembro de 2025

### Esta Semana
- [ ] Implementar DFA tokenizer completo
- [ ] Testar com 100 moléculas básicas
- [ ] Escrever seção de Metodologia (artigo)

### Próximas 2 Semanas
- [ ] Parser Shunting Yard completo
- [ ] Estrutura CSR funcional
- [ ] Primeiros benchmarks vs RDKit

---

**Manutenção**: Este TODO é atualizado semanalmente  
**Tracking**: Issues do GitHub para tarefas específicas
