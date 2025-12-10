# TODO - libsml Roadmap

> Última atualização: 9 de dezembro de 2025 - Shortest Paths COMPLETO
> Estado: Phase 1 COMPLETA + Graph Algorithms: 10 algoritmos implementados
> Próximo: Voltar para **Commit**: (pendente) (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 3210-3380), `tests/unit/test_communities.c` (370+ linhas)
**Referências**: Blondel et al. (2008), Newman & Girvan (2004), Fortunato (2010)
**Complexidade**: O(V × E) - greedy modularity optimization
**Paper Potencial**: "Community Detection for Scaffold Decomposition in Drug-Like Molecules"

### ✨ SHORTEST PATHS (9 dez 2025) - COMPLETO

- [x] **BFS-Based Distance Calculations**
  - [x] Single-source shortest paths: BFS from a vertex to all others
  - [x] All-pairs shortest paths: Distance matrix computation
  - [x] Molecular diameter: Maximum eccentricity (longest path)
  - [x] Molecular radius: Minimum eccentricity (most central atom)
  - [x] Vertex eccentricity: Maximum distance from a vertex
  - [x] APIs: `smiles_shortest_path_bfs()`, `smiles_all_pairs_distances()`, `smiles_molecular_diameter()`, `smiles_molecular_radius()`, `smiles_eccentricity()`
  - [x] 8/8 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Drug Design**
  - [x] Bond distance calculations: Path length between atoms
  - [x] Fragment proximity analysis: Distance-based fragment linking
  - [x] Molecular shape descriptors: Diameter & radius characterize compactness
  - [x] Binding site analysis: Distance from active site to pharmacophore
  - [x] Topological indices: Wiener index (sum of all distances)
  - [x] QSAR/QSPR modeling: Distance matrices as molecular features
  - [x] Center identification: Find central atoms for docking
  - [x] Path-based fingerprints: Encode substructures by path length

- [x] **Test Coverage**
  - [x] Linear chains: pentane distances [0,1,2,3,4]
  - [x] Rings: benzene diameter = 3 bonds (hexagon)
  - [x] Star graphs: neopentane (diameter=2, center ecc=1)
  - [x] Fused rings: naphthalene (diameter=5, elongated structure)
  - [x] All-pairs: matrix symmetry d(i,j)=d(j,i), diagonal d(i,i)=0
  - [x] Radius: pentane radius=2 (minimum eccentricity)
  - [x] Edge cases: single atom (trivial distances), null inputs

- [x] **Key Insights Learned**
  - [x] Linear chains: diameter ≈ N-1 (full chain length)
  - [x] Regular rings: diameter = ⌈ring_size/2⌉ (benzene: 3 bonds)
  - [x] Branched molecules: smaller diameter (more compact)
  - [x] Star topology: diameter=2, center has eccentricity=1
  - [x] Fused rings: elongated → higher diameter vs single rings
  - [x] Radius ≤ Diameter ≤ 2×Radius (graph theory property)
  - [x] BFS for unweighted graphs: O(V+E) single-source, O(V²) all-pairs

**Commit**: (pendente) (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 3480-3680), `tests/unit/test_shortest_paths.c` (250+ linhas)
**Referências**: Cormen et al. (2009), Dijkstra (1959), Floyd (1962), Buckley & Harary (1990)
**Complexidade**: O(V+E) BFS, O(V²+V×E) all-pairs ≈ O(V²) for sparse molecular graphs
**Paper Potencial**: "Molecular Distance Metrics: Shortest Paths for QSAR/QSPR Modeling"

### ✨ CLUSTERING COEFFICIENTS (9 dez 2025) - COMPLETO fundamental e enriquecer tese

---

## SUMÁRIO DO PROJETO (Auditoria: 9 dez 2025)

### Estado Atual
- **Código**: 4,200+ linhas em smiles.h (header-only)
- **Testes**: 179 testes, 320+ assertions, 100% passing
- **Performance**: 1.358M mol/s parsing, 558k mol/s SSSR
- **Features**: Parsing completo, SSSR, valência, isótopos, estereoquímica, i18n, **10 algoritmos de grafos avançados**

### Test Coverage
| Suite | Tests | Status |
|-------|-------|--------|
| test_main | 23 | 100% OK |
| test_stereo | 5 | 100% OK |
| test_valence | 21 | 100% OK |
| test_isotopes | 7 | 100% OK |
| test_i18n | 11 | 100% OK |
| test_sssr | 16 | 100% OK |
| test_aromaticity | 11 | 100% OK ✨ |
| test_pagerank | 10 | 100% OK ✨ |
| test_betweenness | 10 | 100% OK ✨ |
| test_entropy | 11 | 100% OK ✨ |
| test_substructure | 12 | 100% OK ✨ |
| test_degree_closeness | 11 | 100% OK ✨ |
| test_graph_entropy | 12 | 100% OK ✨ |
| test_clustering | 12 | 100% OK ✨ |
| test_communities | 10 | 100% OK ✨ |
| test_shortest_paths | 8 | 100% OK ✨ NEW |
| **TOTAL** | **179** | **100%** |

### Implemented APIs (35 funções públicas)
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
bool smiles_detect_aromaticity(SmilesGraph*);

// Graph Algorithms - Centrality ✨
bool smiles_molecular_pagerank(const SmilesGraph*, float*, float, int, float);
int smiles_predict_reactive_site(const SmilesGraph*, const float*);
bool smiles_betweenness_centrality(const SmilesGraph*, float*);
int smiles_identify_linkers(const SmilesGraph*, const float*, int*, int, float);
bool smiles_degree_centrality(const SmilesGraph*, float*);
bool smiles_normalized_degree_centrality(const SmilesGraph*, float*);
bool smiles_closeness_centrality(const SmilesGraph*, float*);

// Graph Algorithms - Entropy & Complexity ✨
float smiles_molecular_entropy(const SmilesGraph*);  // Shannon entropy (atom types)
const char* smiles_classify_complexity(float);
float smiles_graph_entropy(const SmilesGraph*);  // Topological entropy (Dehmer)
int smiles_count_chiral_centers(const SmilesGraph*);  // Chirality detection
float smiles_chirality_entropy(const SmilesGraph*);  // Stereochemical entropy
float smiles_total_entropy(const SmilesGraph*);  // Combined entropy

// Graph Algorithms - Clustering ✨
bool smiles_local_clustering_coefficient(const SmilesGraph*, float*);
float smiles_global_clustering_coefficient(const SmilesGraph*);
float smiles_transitivity(const SmilesGraph*);

// Graph Algorithms - Community Detection ✨
int smiles_detect_communities(const SmilesGraph*, int*);
float smiles_modularity(const SmilesGraph*, const int*, int);

// Graph Algorithms - Shortest Paths ✨
int smiles_shortest_path_bfs(const SmilesGraph*, int, int*);  // NEW
int smiles_all_pairs_distances(const SmilesGraph*, int*);  // NEW
int smiles_molecular_diameter(const SmilesGraph*);  // NEW
int smiles_molecular_radius(const SmilesGraph*);  // NEW
int smiles_eccentricity(const SmilesGraph*, int);  // NEW

// Graph Algorithms - Substructure Search ✨
bool smiles_is_substructure(const SmilesGraph*, const SmilesGraph*);
int smiles_find_substructure_matches(const SmilesGraph*, const SmilesGraph*, int*, int);

// i18n/a11y
const char* smiles_strerror(SmilesError, const char* lang);
char* smiles_describe_structure(const SmilesGraph*, const char* lang);
```

### Next Immediate Steps
1. ✅ ~~Aromaticidade (Hückel rule)~~ - COMPLETO (11/11 tests)
2. ✅ ~~PageRank molecular~~ - COMPLETO (10/10 tests)
3. ✅ ~~Betweenness centrality~~ - COMPLETO (10/10 tests)
4. ✅ ~~Shannon Entropy~~ - COMPLETO (11/11 tests)
5. ✅ ~~A* Substructure Search~~ - COMPLETO (12/12 tests)
6. ✅ ~~Degree/Closeness Centrality~~ - COMPLETO (11/11 tests)
7. ✅ ~~Graph Entropy + Chirality~~ - COMPLETO (12/12 tests)
8. ✅ ~~Clustering Coefficients~~ - COMPLETO (12/12 tests)
9. ✅ ~~Community Detection~~ - COMPLETO (10/10 tests)
10. ✅ ~~Shortest Paths~~ - COMPLETO (8/8 tests)
10. **Shortest Paths** - PRÓXIMO (1-2h)
11. Voltar para química fundamental + tese

// Algorithms
bool smiles_detect_rings(SmilesGraph*);
bool smiles_validate_valence(const SmilesGraph*);
bool smiles_detect_aromaticity(SmilesGraph*);

// Graph Algorithms - Centrality ✨
bool smiles_molecular_pagerank(const SmilesGraph*, float*, float, int, float);
int smiles_predict_reactive_site(const SmilesGraph*, const float*);
bool smiles_betweenness_centrality(const SmilesGraph*, float*);
int smiles_identify_linkers(const SmilesGraph*, const float*, int*, int, float);
bool smiles_degree_centrality(const SmilesGraph*, float*);  // NEW
bool smiles_normalized_degree_centrality(const SmilesGraph*, float*);  // NEW
bool smiles_closeness_centrality(const SmilesGraph*, float*);  // NEW

// Graph Algorithms - Entropy & Complexity ✨
float smiles_molecular_entropy(const SmilesGraph*);
const char* smiles_classify_complexity(float);

// Graph Algorithms - Substructure Search ✨
bool smiles_is_substructure(const SmilesGraph*, const SmilesGraph*);
int smiles_find_substructure_matches(const SmilesGraph*, const SmilesGraph*, int*, int);

// i18n/a11y
const char* smiles_strerror(SmilesError, const char* lang);
char* smiles_describe_structure(const SmilesGraph*, const char* lang);
```

### Next Immediate Steps
1. ✅ ~~Aromaticidade (Hückel rule)~~ - COMPLETO (11/11 tests)
2. ✅ ~~PageRank molecular~~ - COMPLETO (10/10 tests)
3. ✅ ~~Betweenness centrality~~ - COMPLETO (10/10 tests)
4. ✅ ~~Shannon Entropy~~ - COMPLETO (11/11 tests)
5. ✅ ~~A* Substructure Search~~ - COMPLETO (12/12 tests)
6. ✅ ~~Degree/Closeness Centrality~~ - COMPLETO (11/11 tests)
7. **Graph Entropy (quirality detection)** - PRÓXIMO (2-3h)
8. Clustering Coefficients - 1-2h
9. Deploy VitePress docs - 1h

---

##  RECÉM CONCLUÍDO

### ✨ COMMUNITY DETECTION (9 dez 2025) - COMPLETO

- [x] **Louvain-style Modularity Optimization**
  - [x] Greedy algorithm for module identification
  - [x] Modularity Q = (1/2m) × Σ[A_ij - (k_i×k_j)/2m] × δ(c_i, c_j)
  - [x] Community assignment: group densely connected atoms
  - [x] Greedy optimization: move vertices to maximize modularity
  - [x] APIs: `smiles_detect_communities()`, `smiles_modularity()`
  - [x] 10/10 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Drug Design**
  - [x] Scaffold decomposition: Separate core from substituents
  - [x] Functional group identification: Detect modules (COOH, NH2, etc.)
  - [x] Ring system separation: Identify individual/fused rings
  - [x] Fragment-based design: Partition molecules into fragments
  - [x] Retrosynthesis planning: Identify disconnection points
  - [x] Protein-ligand binding: Separate binding vs non-binding regions
  - [x] Module-based library design: Combinatorial chemistry planning

- [x] **Test Coverage**
  - [x] Linear molecules: pentane (1 community)
  - [x] Rings: benzene (single community)
  - [x] Ring + substituent: toluene (potential 2 communities)
  - [x] Fused rings: naphthalene (tightly connected system)
  - [x] Star graphs: neopentane (hub topology)
  - [x] Complex drugs: aspirin (multi-module structure)
  - [x] Biphenyl: two connected rings
  - [x] Modularity validation: Q ∈ [-0.5, 1.0]
  - [x] Edge cases: single atom, null inputs

- [x] **Key Insights Learned**
  - [x] Small molecular graphs (< 20 atoms) typically form 1 community
  - [x] Modularity Q = -0.5 for single community (baseline)
  - [x] Q > 0 indicates better-than-random community structure
  - [x] Molecular graphs are densely connected (low Q typical)
  - [x] Useful for larger molecules (drugs, natural products)
  - [x] Algorithm is greedy (local optimum, not guaranteed global)

**Commit**: (pendente) (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 3210-3380), `tests/unit/test_communities.c` (370+ linhas)
**Referências**: Blondel et al. (2008), Newman & Girvan (2004), Fortunato (2010)
**Complexidade**: O(V × E) - greedy modularity optimization
**Paper Potencial**: "Community Detection for Scaffold Decomposition in Drug-Like Molecules"

### ✨ CLUSTERING COEFFICIENTS (9 dez 2025) - COMPLETO

- [x] **Triangle Density & Local Neighborhood Analysis**
  - [x] Local Clustering Coefficient: C(v) = 2×T(v) / (k(v) × (k(v)-1))
  - [x] Triangle counting: Check all pairs of neighbors for connectivity
  - [x] Global Clustering: Average of local coefficients over all vertices
  - [x] Transitivity: T = 3×triangles / triads (weighted by degree)
  - [x] APIs: `smiles_local_clustering_coefficient()`, `smiles_global_clustering_coefficient()`, `smiles_transitivity()`
  - [x] 12/12 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Química Molecular**
  - [x] Rigidity detection: high clustering → cyclic/rigid structures
  - [x] Bond order analysis: triangle density correlates with π-system overlap
  - [x] Conformational stability: high clustering → limited rotational freedom
  - [x] Scaffold identification: core structures have higher clustering
  - [x] Ring system analysis: cyclopropane C=1.0 (perfect triangle)
  - [x] Structural classification: distinguish linear vs cyclic vs cage molecules
  - [x] Important insight: Hexagonal rings (benzene) have C=0 (no triangles)
  - [x] Cage structures: Cubane/Adamantane C=0 (square/hexagonal faces)

- [x] **Test Coverage**
  - [x] Linear molecules: propane, isobutane (C=0)
  - [x] Rings: benzene (C=0, hexagon), cyclopropane (C=1.0, triangle)
  - [x] Fused rings: naphthalene (polycyclic aromatics)
  - [x] Star graphs: neopentane (hub with no triangles)
  - [x] Substituents: toluene (ring + branch)
  - [x] Cage structures: cubane (square faces), adamantane (cyclohexane chairs)
  - [x] Global vs transitivity: regular vs irregular graphs
  - [x] Edge cases: single atom, null inputs

- [x] **Key Insights Learned**
  - [x] Clustering measures TRIANGLES specifically, not general cyclicity
  - [x] Hexagonal rings (benzene, naphthalene) have C=0 despite being cyclic
  - [x] Only small rings (3-membered) or fused rings create triangles
  - [x] Rigidity ≠ high clustering (adamantane is rigid but C=0)
  - [x] For molecular graphs, clustering is rare (most C≈0)

**Commit**: (pendente) (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 2880-3050), `tests/unit/test_clustering.c` (460+ linhas)
**Referências**: Watts & Strogatz (1998), Newman (2003), Saramäki et al. (2007)
**Complexidade**: O(V × degree²) - triangle counting dominates
**Paper Potencial**: "Clustering Coefficients in Molecular Graphs: Triangle Density Analysis"

### ✨ GRAPH ENTROPY + CHIRALITY DETECTION (9 dez 2025) - COMPLETO

- [x] **Information-Theoretic Molecular Complexity**
  - [x] Graph Entropy: Dehmer's information functional I_f(G) = -Σ f(v)/c × log₂(f(v)/c)
  - [x] Degree-based functional: f(v) = degree(v) + 1
  - [x] Chirality Detection: Simplified Cahn-Ingold-Prelog rules
  - [x] Chiral Centers: Carbon with 3+ unique substituents
  - [x] Chirality Entropy: H_chiral = n (n = number of chiral centers, 2^n stereoisomers)
  - [x] Total Entropy: H_total = H_topology + H_chirality
  - [x] APIs: `smiles_graph_entropy()`, `smiles_count_chiral_centers()`, `smiles_chirality_entropy()`, `smiles_total_entropy()`
  - [x] 12/12 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Drug Design**
  - [x] Molecular diversity: higher entropy = more diverse/complex structures
  - [x] Library design: maximize entropy for diverse compound collections
  - [x] Synthetic accessibility: correlates with synthesis difficulty
  - [x] Drug-likeness: optimal entropy range for lead compounds
  - [x] Scaffold hopping: structurally diverse but functionally similar
  - [x] Enantiomer distinction: (R) vs (S) biological activity differences
  - [x] Chiral drug design: >50% of drugs are chiral
  - [x] Stereospecific binding: receptor interactions depend on stereochemistry

- [x] **Test Coverage**
  - [x] Graph entropy: methane, ethane, isobutane, benzene, aspirin
  - [x] Chirality: achiral molecules, lactic acid, explicit stereo (@,@@), multiple centers
  - [x] Combined entropy: achiral (topo only), simple chiral, complex chiral drugs
  - [x] Chemistry interpretation: natural products vs synthetic compounds

**Commit**: ea32d1b (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 2700-2900), `tests/unit/test_graph_entropy.c` (450+ linhas)
**Referências**: Dehmer (2008), Bonchev & Trinajstić (1977), Bertz (1981), Cahn et al. (1966), Randić (2001)
**Complexidade**: O(V) graph entropy, O(V×degree) chirality detection
**Paper Potencial**: "Molecular Diversity via Graph Entropy and Chirality" (JChemInf)

### ✨ DEGREE & CLOSENESS CENTRALITY (9 dez 2025) - COMPLETO

- [x] **Fundamental Centrality Measures**
  - [x] Degree Centrality: O(V) - count of edges per atom
  - [x] Normalized Degree: degree / (n-1) for size-independent comparison
  - [x] Closeness Centrality: O(V²) - BFS-based all-pairs shortest paths
  - [x] Formula: C(v) = (n-1) / Σ d(v,u)
  - [x] API: `smiles_degree_centrality()`, `smiles_normalized_degree_centrality()`, `smiles_closeness_centrality()`
  - [x] 11/11 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Drug Design**
  - [x] Hub detection: identify highly connected atoms (binding hotspots)
  - [x] Drug target identification: central atoms in protein-ligand interactions
  - [x] Binding site prediction: high-degree atoms participate in binding
  - [x] Scaffold analysis: core atoms with many connections
  - [x] Central atom identification: atoms equidistant from all others
  - [x] Metabolic stability: central atoms protected from metabolism
  - [x] Core-periphery detection: distinguish scaffold from substituents

- [x] **Test Coverage**
  - [x] Degree tests: simple chain, branched (quaternary), benzene, normalized, single atom
  - [x] Closeness tests: linear chain, branched, benzene, single atom, star graph
  - [x] Combined analysis: degree vs closeness correlation
  - [x] Chemistry interpretation: quaternary carbons, scaffold cores

**Commit**: 92b9820 (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 2510-2700), `tests/unit/test_degree_closeness.c` (410+ linhas)
**Referências**: Freeman (1978), Sabidussi (1966), Batista (2008), Estrada (2006)
**Paper Potencial**: "Centrality Measures for Rational Drug Design" (J Comput Aided Mol Des)

### ✨ A* SUBSTRUCTURE SEARCH (9 dez 2025) - COMPLETO

- [x] **VF2-Inspired Backtracking for Subgraph Isomorphism**
  - [x] Atom type and bond type compatibility checking
  - [x] Degree consistency verification for pruning
  - [x] Fixed degree sequence filter (query atoms can match higher degree targets)
  - [x] Support for single and multiple match detection
  - [x] API: `smiles_is_substructure()` e `smiles_find_substructure_matches()`
  - [x] 12/12 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Cheminformatics**
  - [x] Drug screening: find pharmacophores in molecular databases
  - [x] Structure validation: verify functional group presence
  - [x] SMARTS matching: pattern-based molecular queries
  - [x] Fragment-based drug discovery: scaffold identification
  - [x] Functional group detection (carboxyl, ester, pyridine)

- [x] **Test Coverage**
  - [x] Basic patterns: self-match, simple chain, benzene in toluene/naphthalene
  - [x] Functional groups: carboxyl in aspirin, ester linkage, pyridine patterns
  - [x] Edge cases: empty query, size mismatch, heteroatom mismatch
  - [x] Multiple matches: find all carbon atoms in isobutane

**Commit**: 0832af5 (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 2193-2520), `tests/unit/test_substructure.c` (360+ linhas)
**Referências**: Cordella et al. (2004) VF2, Ullmann (1976), Raymond & Willett (2002)
**Complexidade**: O(V_target^V_query) worst case, optimized with backtracking pruning
**Paper Potencial**: "Efficient Substructure Search in Chemical Databases" (JCIM)

### ✨ SHANNON ENTROPY (9 dez 2025) - COMPLETO

- [x] **Information-Theoretic Molecular Complexity**
  - [x] Shannon entropy: H = -Σ(p_i × log₂ p_i)
  - [x] Atom type distribution analysis (C, N, O, S, P)
  - [x] Complexity classification (simple/moderate/complex)
  - [x] API: `smiles_molecular_entropy()` e `smiles_classify_complexity()`
  - [x] 11/11 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  
- [x] **Aplicações em Drug Design**
  - [x] Drug-likeness assessment
  - [x] Complexity scoring (fragment→lead→drug progression)
  - [x] Library diversity analysis
  - [x] Synthetic accessibility prediction (correlação com SA score)

- [x] **Test Coverage**
  - [x] Moléculas simples (single atom type H=0)
  - [x] Distribuição igual (maximum entropy H=2.0 para 4 tipos)
  - [x] Fármacos (etanol, aspirina, cafeína)
  - [x] Edge cases (single atom, equal distribution)

**Commit**: 2ac3475 (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 2130-2195), `tests/unit/test_entropy.c` (280+ linhas)
**Referências**: Shannon (1948), Ertl & Schuffenhauer (2009), Bertz (1981)
**Paper Potencial**: "Molecular Complexity via Information Entropy" (MolInf)

### ✨ BETWEENNESS CENTRALITY (9 dez 2025) - COMPLETO

- [x] **Brandes' Algorithm para Grafos Moleculares**
  - [x] Algoritmo de Brandes (2001) - O(V·E) para grafos não ponderados
  - [x] BFS para caminhos mais curtos + back-propagation de dependências
  - [x] Estruturas de dados eficientes (Stack/Queue inline)
  - [x] API: `smiles_betweenness_centrality()` e `smiles_identify_linkers()`
  - [x] 10/10 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  - [x] Cleanup completo de todas alocações temporárias
  
- [x] **Aplicações em Drug Design**
  - [x] Identificação de átomos "linker" conectando grupos funcionais
  - [x] Otimização de scaffolds (scaffold hopping)
  - [x] Design de PROTACs (linker optimization)
  - [x] Prodrugs (identificação de ligações cliváveis)
  - [x] Fragment-based drug discovery

- [x] **Test Coverage**
  - [x] Moléculas simétricas (benzeno, ciclopropano)
  - [x] Cadeias lineares (centro tem maior BC)
  - [x] Moléculas ramificadas (ponto de ramificação)
  - [x] Fármacos (aspirina - detecção de linker éster)
  - [x] Pontes (bifenila - átomos conectando anéis)
  - [x] Edge cases (átomo único, anéis fundidos)

**Commit**: 4af0823 (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 1800-2100), `tests/unit/test_betweenness.c` (320+ linhas)
**Referências**: Brandes (2001), Freeman (1977), Batista (2008)
**Paper Potencial**: "Betweenness Centrality for Rational Linker Design" (JMedChem)

### ✨ MOLECULAR PAGERANK (9 dez 2025) - COMPLETO

- [x] **PageRank para Grafos Moleculares**
  - [x] Power iteration com damping factor (0.85 default)
  - [x] Convergência em 30-50 iterações para moléculas típicas
  - [x] Edge case handling (single atom = PR 1.0)
  - [x] API: `smiles_molecular_pagerank()` e `smiles_predict_reactive_site()`
  - [x] 10/10 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  - [x] Fix de idempotência em `smiles_detect_rings()`
  
- [x] **Aplicações**
  - [x] Predição de densidade eletrônica em aromáticos
  - [x] Identificação de sítios de substituição eletrofílica
  - [x] Correlação com NMR chemical shifts (potencial)
  - [x] Padrões de deslocalização de carga

- [x] **Test Coverage**
  - [x] Moléculas simétricas (benzeno, ciclopentano)
  - [x] Moléculas assimétricas (tolueno, piridina)
  - [x] Sistemas fundidos (naftaleno)
  - [x] Predição de reatividade
  - [x] Edge cases (cadeias lineares, átomo único)
  - [x] Validação de parâmetros de convergência

**Commit**: ccfabfa (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 1620-1720), `tests/unit/test_pagerank.c` (450+ linhas)
**Referências**: Page & Brin (1998), Estrada (2010), Balaban (1985)

### ✨ AROMATICITY DETECTION (9 dez 2025) - COMPLETO

- [x] **Detecção de Aromaticidade (Hückel Rule)**
  - [x] Implementado enum `SmilesAromaticity` (NONE, TRUE, UNKNOWN)
  - [x] Adicionado campo `is_aromatic` em `SmilesAtom`
  - [x] Função `smiles_detect_aromaticity()` com regra de Hückel (4n+2 elétrons π)
  - [x] Criação automática de ligações aromáticas para átomos lowercase (c, n, o, s, p)
  - [x] Contagem de elétrons π por tipo de átomo com contexto de ring size
  - [x] Correção da validação de valência para aromáticos (MAX_VALENCE_AROMATIC[])
  - [x] 11/11 testes passando (100%)
  - [x] Suporte para pyrrole ([nH]1cccc1) com notação especial
  - [x] Suporte para sistemas fundidos (naftaleno)
  
- [x] **Bug Fixes Críticos**
  - [x] Aromatic bond valence: 2 → 1 (permitiu parsing de naftaleno)
  - [x] SSSR deduplication: sistemas fundidos geravam rings duplicados
  - [x] Ring-aware π electron counting (pyrrole N = 2 em ring-5)

**Commits**: e010ad9, 2fe8076 (9 de dezembro de 2025)
**Arquivo**: `include/smiles.h` (linhas 1520-1620), `tests/unit/test_aromaticity.c` (363 linhas)
**Documentação**: AROMATICITY_IMPLEMENTATION_STATUS.md, SSSR_REFACTORING.md

### INTERNACIONALIZAÇÃO E ACESSIBILIDADE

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

### 2.0 Aromaticity Detection - ✅ COMPLETO (9 dez 2025)

- [x] **Detecção de Aromaticidade (Hückel Rule)** - COMPLETO
  - [x] Implementado enum `SmilesAromaticity` (NONE, TRUE, UNKNOWN)
  - [x] Adicionado campo `is_aromatic` em `SmilesAtom`
  - [x] Função `smiles_detect_aromaticity()` com regra de Hückel (4n+2 elétrons π)
  - [x] Criação automática de ligações aromáticas para átomos lowercase (c, n, o, s, p)
  - [x] Contagem de elétrons π por tipo de átomo (C=1, N=1, O=2, S=2)
  - [x] Correção da validação de valência para aromáticos (MAX_VALENCE_AROMATIC[])
  - [x] 11/11 testes passando (100%)
  - [x] Suporte para pyrrole ([nH]1cccc1)
  - [x] Suporte para sistemas fundidos (naftaleno, antraceno)
  - [x] Bug fixes: aromatic bond valence, SSSR deduplication
  - **Status**: PRODUCTION READY
  - **Commits**: e010ad9, 2fe8076
  - **Arquivo**: `include/smiles.h` (lines ~1520-1620), `tests/unit/test_aromaticity.c`
  - **Documentação**: AROMATICITY_IMPLEMENTATION_STATUS.md, SSSR_REFACTORING.md

### 2.1 Centrality Algorithms

- [x] **PageRank Molecular** - ✅ COMPLETO (9 dez 2025)
  - [x] Implementar algoritmo PageRank adaptado para grafos moleculares
  - [x] API: `smiles_molecular_pagerank(graph, pagerank, damping, max_iter, tol)`
  - [x] API: `smiles_predict_reactive_site(graph, pagerank)` para reatividade aromática
  - [x] Predição de reatividade aromática baseada em densidade eletrônica
  - [x] Power iteration com convergência típica em 30-50 iterações
  - [x] Edge case handling (single atom, linear chains)
  - [x] 10/10 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  - [x] Fix de idempotência em `smiles_detect_rings()`
  - **Status**: PRODUCTION READY
  - **Commit**: ccfabfa
  - **Arquivo**: `include/smiles.h` (lines 1620-1720), `tests/unit/test_pagerank.c` (450+ linhas)
  - **Referências**: Page & Brin (1998), Estrada (2010), Balaban (1985)
  - **Aplicações**: 
    - Predição de NMR chemical shifts (potencial paper JCIM)
    - Identificação de sítios de substituição eletrofílica
    - Análise de deslocalização de carga em conjugados
  - **Próximo**: Validação experimental com NMRSHIFTDB dataset

- [x] **Betweenness Centrality** - ✅ COMPLETO (9 dez 2025)
  - [x] Implementar algoritmo de Brandes (2001) para betweenness
  - [x] API: `smiles_betweenness_centrality(graph, betweenness)`
  - [x] API: `smiles_identify_linkers(graph, betweenness, linkers, max, threshold)`
  - [x] Identificação de átomos "linker" em fármacos
  - [x] BFS para caminhos mais curtos + back-propagation
  - [x] Estruturas Stack/Queue eficientes inline
  - [x] 10/10 testes passando (100% coverage)
  - [x] Zero memory leaks (AddressSanitizer clean)
  - [x] Cleanup completo de alocações temporárias
  - **Status**: PRODUCTION READY
  - **Commit**: 4af0823
  - **Arquivo**: `include/smiles.h` (lines 1800-2100), `tests/unit/test_betweenness.c` (320+ linhas)
  - **Referências**: Brandes (2001), Freeman (1977), Batista (2008)
  - **Aplicações**:
    - Drug design: identificar linkers modificáveis
    - Scaffold hopping: otimização de frameworks
    - PROTAC design: otimização de linkers
    - Prodrug design: identificar ligações cliváveis
  - **Paper Potencial**: "Betweenness Centrality for Rational Linker Design" (JMedChem)
  - **Estimativa**: 3-4 horas ✅ CONCLUÍDO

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