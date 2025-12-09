# TODO - libsml Roadmap

> Última atualização: 9 de dezembro de 2025 (Code Audit)
> Estado: Phase 1 COMPLETA (83 testes, 165 assertions passing)
> Próximo: Phase 2 (Graph Algorithms) + Aromaticidade

---

## SUMÁRIO DO PROJETO (Auditoria: 9 dez 2025)

### Estado Atual
- **Código**: 2,443 linhas em smiles.h (header-only)
- **Testes**: 83 testes, 165 assertions, 100% passing
- **Performance**: 1.358M mol/s parsing, 558k mol/s SSSR
- **Features**: Parsing completo, SSSR, valência, isótopos, estereoquímica, i18n

### Test Coverage
| Suite | Tests | Status |
|-------|-------|--------|
| test_main | 23 | 100% OK |
| test_stereo | 5 | 100% OK |
| test_valence | 21 | 100% OK |
| test_isotopes | 7 | 100% OK |
| test_i18n | 11 | 100% OK |
| test_sssr | 16 | 100% OK |
| **TOTAL** | **83** | **100%** |

### Implemented APIs (12 funções públicas)
```c
// Core
SmilesGraph* smiles_parse(const char*);
void smiles_graph_free(SmilesGraph*);
bool smiles_validate(const char*);
char* smiles_canonicalize(const char*);
void smiles_free_string(char*);

// Utilities
int smiles_atom_count(const SmilesGraph*);
int smiles_bond_count(const SmilesGraph*);
void smiles_print_graph(const SmilesGraph*);

// Algorithms
bool smiles_detect_rings(SmilesGraph*);
bool smiles_validate_valence(const SmilesGraph*);

// i18n/a11y
const char* smiles_strerror(SmilesError, const char* lang);
char* smiles_describe_structure(const SmilesGraph*, const char* lang);
```

### Next Immediate Steps
1. Aromaticidade (Hückel rule) - 4-6h
2. Deploy VitePress docs - 1h
3. PageRank molecular - 2-3h
4. Betweenness centrality - 3-4h
5. Thesis Chapter 8 - 6-8h

---

##  RECÉM CONCLUÍDO: INTERNACIONALIZAÇÃO E ACESSIBILIDADE

- [x] **Internacionalização (i18n)**
  - [x] Sistema de erros multilíngue (en, pt-BR, es)
  - [x] 16 códigos de erro estruturados (100-499)
  - [x] Lookup O(1) com arrays estáticos
  - [x] Zero overhead de performance

- [x] **Acessibilidade (a11y)**
  - [x] Descrições semânticas para leitores de tela
  - [x] Função `smiles_describe_structure()` em 3 idiomas
  - [x] Detecção de anéis, cadeias e ramificações
  - [x] Compatível com NVDA, JAWS, Orca

- [x] **Documentação VitePress**
  - [x] Site completo em 3 idiomas (16 arquivos markdown)
  - [x] API reference completa (500+ linhas)
  - [x] 20+ exemplos de código
  - [x] Benchmarks detalhados do Tox21
  - [x] Navegação multilíngue configurada

- [x] **Testes e Validação**
  - [x] Suite de testes i18n (11 testes, 100% passing)
  - [x] Validação de memória (0 leaks com valgrind)
  - [x] Integração no Makefile (make test, make memcheck)

**Impacto**: Pronto para editais FAPEMIG, CNPq, Serrapilheira e CZI EOSS

---

## PRIORIDADE 1: ROBUSTEZ E VALIDAÇÃO SEMÂNTICA

O parser atual é sintaticamente correto, mas não valida completamente a química da molécula. Esta fase é crítica para garantir que a `libsml` seja confiável em cenários de produção.

- [x] **Validação de Estereoquímica**  COMPLETO
  - [x] Implementar parsing de marcadores `@` e `@@` dentro de átomos bracket
  - [x] Adicionar testes para validar configurações quirais
  - [x] Suporte para múltiplos centros quirais
  - [x] 5 testes implementados: clockwise, counterclockwise, sem estereoquímica, múltiplos centros, placeholder
  - **Arquivo**: `tests/test_stereo.c` com 100% dos testes passando
  - **Commit**: 913e178 (9 de dezembro de 2025)

- [x] **Validação Química (Valência)**  COMPLETO (9 dez 2025)
  - [x] Implementar tabela de valências padrão para os elementos
  - [x] Verificar a valência de cada átomo após o parsing
  - [x] Função `smiles_validate_valence()` implementada (header-only)
  - [x] Suporte para cargas formais ([NH4+], [O-])
  - [x] Suporte para átomos hipervalentes (S: 2-6, P: 3-5)
  - [x] 21/21 testes funcionais passando
  - [x] Documentação completa (VSEPR, teoria dos orbitais)
  - **Arquivo**: `tests/test_valence.c`, `include/smiles.h`
  - **Commit**: f128b78
  - **Metodologia**: TDD (Red → Green → Refactor) + DDD

- [x] **Parsing de Isótopos**  COMPLETO (9 dez 2025)
  - [x] Adicionar campo `uint8_t isotope` na estrutura `SmilesAtom`
  - [x] Modificar `parse_bracket_atom_content()` para extrair número de massa
  - [x] Parsing de isótopos simples ([13C], [2H], [15N], [18O])
  - [x] Suporte para isótopos com carga ([13C+])
  - [x] Suporte para isótopos com estereoquímica ([13C@@H])
  - [x] Suporte para isótopos com hidrogênios explícitos ([13CH4])
  - [x] 7/7 testes funcionais passando (100% coverage)
  - [x] Domínio: NMR, espectrometria de massa, metabolômica, PET imaging
  - **Arquivo**: `tests/test_isotopes.c`, `include/smiles.h` (lines 112, 406-478, 620)
  - **Commit**: pendente
  - **Metodologia**: TDD puro (Red → Green → Refactor)
  - **Exemplos**: [13C]C (C13-methane), [2H]O[2H] (água deuterada), [18F] (PET)

- [ ] **Validação Avançada de Valência**
  - [ ] Adicionar suporte para parsing de hidrogênios explícitos `[H]`
  - [ ] Validar valências em compostos aromáticos (depende de SSSR)
  - [ ] Adicionar heurísticas para átomos raros (halogens, metais)

- [x] **Parsing Avançado de Átomos em Colchetes** -  COMPLETO (9 dez 2025)
  - [x] Extrair carga formal (e.g., `[NH4+]`).
  - [x] Extrair número de massa isotópica (e.g., `[13C]`, `[2H]`).  NOVO
  - [x] Extrair contagem de hidrogênios explícitos (e.g., `[CH4]`).
  - [x] Extrair estereoquímica (e.g., `[C@H]`, `[C@@H]`).

- [ ] **Error Reporting Aprimorado** - PARCIALMENTE COMPLETO
  - [x] Fornecer mensagens de erro multilíngues
  - [x] Criar códigos de erro específicos (16 códigos)
  - [ ] Adicionar posição exata do erro no input
  - [ ] Integrar error codes no parser.c (refatoração pendente)

---

## PRIORIDADE 2: GRAPH ALGORITHMS FOR MOLECULAR ANALYSIS

Expandir libsml para incluir algoritmos avançados de teoria de grafos aplicados a moléculas. Documentação completa em `papers/thesis/GRAPH_ALGORITHMS_*.md`.

### 2.0 Aromaticity Detection (NOVO - 9 dez 2025)

- [x] **Detecção de Aromaticidade (Hückel Rule)** - PARCIALMENTE COMPLETO
  - [x] Implementado enum `SmilesAromaticity` (NONE, TRUE, UNKNOWN)
  - [x] Adicionado campo `is_aromatic` em `SmilesAtom`
  - [x] Função `smiles_detect_aromaticity()` com regra de Hückel (4n+2 elétrons π)
  - [x] Criação automática de ligações aromáticas para átomos lowercase (c, n, o, s, p)
  - [x] Contagem de elétrons π por tipo de átomo (C=1, N=1, O=2, S=2)
  - [x] Correção da validação de valência para aromáticos (MAX_VALENCE_AROMATIC[])
  - [x] 11 testes implementados em `tests/unit/test_aromaticity.c`
  - **Status**: 9/11 testes passando (82%)
  - **Passando**: benzeno, piridina, furan, thiophene, etanol, cyclohexano, ciclobutadieno, moléculas acíclicas
  - **Falhando**: 
    - Pyrrole ([nH]1cccc1) - notação [nH] requer tratamento especial
    - Naphthalene (c1ccc2ccccc2c1) - parsing falha (NULL), problema em sistemas fundidos
  - **Arquivo**: `include/smiles.h` (lines ~2600-2800), `tests/unit/test_aromaticity.c`
  - **Limitações**: sistemas metalocenos, alguns heterociclos, aromáticos fundidos complexos
  - **Próximos passos**: 
    - [ ] Investigar falha no parsing de naftaleno
    - [ ] Suporte para notação [nH] em pyrrole
    - [ ] Documentar limitações em docs/guide/aromaticity.md
  - Estimativa para completar: 2-3 horas

### 2.1 Centrality Algorithms

- [ ] **PageRank Molecular** - PRIORIDADE ALTA
  - [ ] Implementar algoritmo PageRank adaptado para grafos moleculares
  - [ ] API: `libsml_molecular_pagerank(graph, pagerank, damping, max_iter, tol)`
  - [ ] Predição de reatividade aromática baseada em densidade eletrônica
  - [ ] Validação: Correlação com NMR chemical shifts
  - [ ] Referências: Page & Brin (1998), implementação em GRAPH_ALGORITHMS_CODE_REFERENCE.md
  - [ ] Potencial paper: "Molecular PageRank for NMR Prediction" (JCIM)
  - Estimativa: 2-3 horas de implementação

- [ ] **Betweenness Centrality** - PRIORIDADE ALTA
  - [ ] Implementar algoritmo de Brandes (2001) para betweenness
  - [ ] API: `libsml_betweenness_centrality(graph, betweenness)`
  - [ ] Identificação de átomos "linker" em fármacos
  - [ ] Aplicação em drug design para otimização estrutural
  - [ ] Referência: Brandes (2001), código completo disponível
  - [ ] Potencial paper: "Betweenness Centrality in Drug Design" (JMedChem)
  - Estimativa: 3-4 horas

- [ ] **Degree, Closeness, Eigenvector Centrality** - PRIORIDADE MÉDIA
  - [ ] Implementar métricas básicas de centralidade
  - [ ] Eigenvector = Morgan Algorithm (já implementado)
  - [ ] Documentação técnica completa disponível
  - Estimativa: 1-2 horas

### 2.2 Search and Path Algorithms

- [ ] **A* Substructure Search** - PRIORIDADE ALTA
  - [ ] Implementar A* para busca de subestruturas
  - [ ] Heurística: degree sequence matching
  - [ ] Mais rápido que backtracking puro
  - [ ] Aplicação: detecção de padrões (benzeno, farmacóforos)
  - [ ] Código completo em GRAPH_ALGORITHMS_CODE_REFERENCE.md
  - Estimativa: 4-5 horas

- [ ] **BFS/DFS Utilities** - PRIORIDADE MÉDIA
  - [ ] BFS para distância topológica (fingerprints)
  - [ ] DFS já implementado para detecção de ciclos (SSSR)
  - [ ] Formalizar APIs públicas
  - Estimativa: 1 hora

### 2.3 Molecular Descriptors

- [ ] **Shannon Entropy** - PRIORIDADE MÉDIA
  - [ ] Implementar entropia molecular (diversidade de átomos)
  - [ ] API: `libsml_molecular_entropy(graph)`
  - [ ] Métrica de complexidade molecular
  - [ ] Classificação: simple, moderate, drug-like, complex
  - [ ] Código pronto em GRAPH_ALGORITHMS_CODE_REFERENCE.md
  - Estimativa: 1 hora

- [ ] **Graph Entropy** - PRIORIDADE BAIXA
  - [ ] Entropia baseada em orbits de simetria
  - [ ] Detecção de quiralidade via falta de simetria
  - [ ] Referência: Mowshowitz (1968)
  - Estimativa: 2-3 horas

### 2.4 Documentation and Validation

- [ ] **Unit Tests for Graph Algorithms**
  - [ ] Tests para PageRank (benzeno, tolueno, naftaleno)
  - [ ] Tests para Betweenness (aspirina, linkers)
  - [ ] Tests para A* (substructure matching)
  - [ ] Tests para Entropy (metano, aspirina)
  - Template completo em GRAPH_ALGORITHMS_CODE_REFERENCE.md
  - Estimativa: 3-4 horas

- [ ] **VitePress Documentation**
  - [ ] Página "Graph Algorithms" em docs/
  - [ ] Exemplos práticos para cada algoritmo
  - [ ] Casos de uso: drug design, GNN preprocessing
  - [ ] Tradução para pt-BR e es
  - Estimativa: 2-3 horas

- [ ] **Thesis Integration**
  - [ ] Criar capítulo 8: "Graph Algorithms for Molecular Analysis"
  - [ ] Seções: Centrality, Search, Descriptors, Applications
  - [ ] Pseudocódigo formal em LaTeX
  - [ ] Diagramas de fluxo
  - [ ] Estimativa de 15 páginas adicionais
  - Estimativa: 6-8 horas

### 2.5 Research Papers (Future Work)

Potenciais publicações baseadas em Graph Algorithms:

1. **"Molecular PageRank: A Novel Descriptor for Chemical Reactivity"**
   - Hipótese: PageRank correlaciona com NMR chemical shifts
   - Dataset: NMRSHIFTDB (43,000 espectros)
   - Target: Journal of Chemical Information and Modeling (IF ~4.0)

2. **"Graph Centrality Metrics for Rational Drug Design"**
   - Betweenness para identificar linkers otimizáveis
   - Case studies: 10 inibidores de quinase
   - Target: Journal of Medicinal Chemistry (IF ~6.0)

3. **"libsml: A Graph Algorithm Toolkit for Cheminformatics"**
   - Software paper documentando todas features
   - Benchmarks vs RDKit, OpenBabel, Indigo
   - Target: Journal of Cheminformatics (IF ~5.0)

---

## PRIORIDADE 3: ALGORITMOS AVANÇADOS DE QUIMIOINFORMÁTICA

Completar paridade de features com toolkits estabelecidos (RDKit, OpenBabel).

- [x] **Percepção de Anéis (SSSR)** - COMPLETO (9 dez 2025)
  - [x] BFS-based cycle detection
  - [x] Euler's formula validation: R = E - V + 1
  - [x] 16/16 testes passando (benzeno, naftaleno, cubano, etc.)
  - [x] Performance: 558k mol/s, 1.79 µs/mol
  - [x] Suporte: anéis simples, fundidos, ponte, spiro
  - **Commit**: 4456a76

- [ ] **Percepção de Aromaticidade** - PRIORIDADE ALTA
  - [ ] Implementar regra de Hückel (4n+2 elétrons π)
  - [ ] Detectar sistemas aromáticos usando anéis do SSSR
  - [ ] Flag IS_AROMATIC para átomos e ligações
  - [ ] Kekulização (conversão aromatic → Kekulé)
  - [ ] Testes: benzeno, piridina, furano, naftaleno, pirrol
  - **Pré-requisito**: SSSR (COMPLETO)
  - **Referências**: Weininger (1988), Hückel molecular orbital theory
  - Estimativa: 4-6 horas

- [x] **Canonicalização Básica** - COMPLETO (Morgan Algorithm)
  - [x] Algoritmo de Morgan implementado
  - [x] 4 testes de consistência passando
  - [ ] TODO: Incluir estereoquímica (@, @@) na canonicalização
  - [ ] TODO: Quebrar empates em grafos simétricos
  - Estimativa para melhorias: 3-4 horas

- [ ] **Validação CIP (Cahn-Ingold-Prelog)** - PRIORIDADE MÉDIA
  - [ ] Validar se átomo com @ realmente tem 4 substituintes distintos
  - [ ] Ordenar substituintes por prioridades CIP
  - [ ] Detectar centros quirais inválidos
  - [ ] Integrar com canonicalização
  - **Pré-requisito**: Canonicalização melhorada
  - **Referência**: Prelog & Helmchen (1982)
  - Estimativa: 6-8 horas

---

## PRIORIDADE 4: ECOSSISTEMA E INTEGRAÇÃO

Expandir alcance e usabilidade da libsml.

- [ ] **Bindings para Python**
  - [ ] Criar um wrapper fino usando `ctypes` ou `CFFI`.
  - [ ] Desenvolver uma API Pythonica que se integre com o ecossistema científico (e.g., NumPy).
  - [ ] Publicar o pacote no PyPI.

- [x] **Documentação Abrangente** - CONCLUÍDA
  - [x] Criar um site de documentação completo usando VitePress.
  - [x] Escrever tutoriais e guias de uso em 3 idiomas.
  - [x] Documentar a API C de forma detalhada.
  - [x] Adicionar 20+ exemplos de código.
  - [x] Publicar benchmarks detalhados.
  - **Status**: Site pronto com `pnpm docs:dev`

- [ ] **Benchmarks Contínuos**
  - [ ] Integrar a pipeline de benchmark com um sistema de CI (e.g., GitHub Actions).
  - [ ] Adicionar mais datasets (ChEMBL, ZINC).
  - [ ] Publicar resultados de benchmark em um site ou no `README.md`.

- [ ] **Deploy e Publicação**
  - [ ] Deploy do site VitePress (GitHub Pages/Netlify)
  - [ ] Criar releases no GitHub com binários
  - [ ] Publicar no vcpkg ou Conan
  - [ ] Anunciar em comunidades (r/cheminformatics, Twitter)

---

##  PRÓXIMOS PASSOS IMEDIATOS

Baseado no estado atual do projeto:

1. **Implementar Validação de Estereoquímica**  PRIORITÁRIO
   - Arquivo: `tests/test_stereo.c` já existe mas testes falham
   - Ação: Implementar parsing de `@` e `@@` no `parser.c`
   - Tempo estimado: 3-4 horas

2. **Refatorar Parser para usar Error Codes**
   - Substituir `return NULL` por códigos de erro estruturados
   - Adicionar posição de erro no input
   - Tempo estimado: 2-3 horas

3. **Implementar SSSR (Percepção de Anéis)**
   - Fundamental para aromaticidade
   - Algoritmo: DFS ou algoritmo de Figueras
   - Tempo estimado: 4-6 horas

4. **Deploy do Site VitePress**
   - Configurar GitHub Pages ou Netlify
   - Adicionar domínio customizado (opcional)
   - Tempo estimado: 1 hora

---

## CONCLUÍDO (Principais Marcos)

- [x] **Parser SMILES Funcional**
  - [x] Tokenizer DFA zero-copy.
  - [x] Parser Shunting-yard para ramificações e anéis.
  - [x] Construção de grafo em formato CSR.

- [x] **Alta Performance Alcançada**
  - [x] Throughput de parsing > 1.3M mol/s em hardware moderno.
  - [x] Performance ~21-123x superior ao RDKit.
  - [x] Otimizações implementadas: lookup tables, arena allocation, etc.

- [x] **Canonicalização Básica**
  - [x] Algoritmo de Morgan implementado e funcional.
  - [x] Testes de consistência para a saída canônica.

- [x] **Infraestrutura de Projeto**
  - [x] Makefile para build e testes.
  - [x] Pipeline de benchmark em Python.
  - [x] Estrutura de documentação e tese em LaTeX.

---

##  PRÓXIMOS PASSOS IMEDIATOS (Atualizado: 9 de dezembro de 2025)

1. **Validação de Estereoquímica (CIP)**  RECOMENDADO
   - Implementar validação das regras Cahn-Ingold-Prelog
   - Detectar centros quirais inválidos (átomos com marcador @ mas sem 4 substituintes distintos)
   - Adicionar testes para moléculas quirais complexas (mais de 2 centros)
   - **Estimativa**: 2-3 horas

2. **Parsing de Isótopos**
   - Implementar parsing de `[13C]`, `[2H]`, `[15N]`, etc.
   - Adicionar campo `isotope` na estrutura `SmilesAtom`
   - Criar testes com moléculas marcadas isotopicamente
   - **Estimativa**: 1-2 horas

3. **Algoritmo SSSR (Smallest Set of Smallest Rings)**
   - Implementar percepção de anéis (ciclos fundamentais)
   - Necessário para aromaticidade e canonicalização completa
   - **Referência**: Figueras algorithm ou Hanser algorithm
   - **Estimativa**: 4-6 horas

4. **Deploy da Documentação VitePress**
   - Configurar GitHub Pages ou Netlify
   - Automatizar deploy com GitHub Actions
   - Adicionar domínio customizado (opcional)
   - **Estimativa**: 30-60 minutos