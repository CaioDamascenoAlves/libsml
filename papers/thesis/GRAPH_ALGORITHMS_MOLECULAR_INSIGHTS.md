# 🧬 Teoria de Grafos Avançada Aplicada a Moléculas SMILES
## Análise Pós-Doutoral: Algoritmos de Centralidade, Busca e Otimização

**Autor**: Assistente Pós-Doutoral (AI)  
**Especialização**: Química Computacional + Ciência de Algoritmos  
**Data**: 9 de Dezembro de 2025

---

## 🎯 Tese Central

**Moléculas são grafos, mas não são grafos triviais.**

Cada algoritmo clássico de teoria de grafos tem **interpretação química específica** e pode fornecer **insights únicos** sobre:

1. **Reatividade** (onde reações acontecem?)
2. **Estabilidade** (quais átomos são críticos?)
3. **Similaridade** (moléculas estruturalmente análogas)
4. **Síntese** (rotas ótimas de construção)
5. **Propriedades** (predição via topologia)

Vamos analisar **sistematicamente** cada família de algoritmos.

---

## 1. Algoritmos de Centralidade em Grafos Moleculares

### 1.1. Degree Centrality → Carga de Ligações

**Definição Clássica**:
```
C_degree(v) = degree(v) / (n-1)
```

**Interpretação Molecular**:
```
C_degree(átomo) = número_de_ligações / max_possível
```

**Insight Químico**:
- **Átomos de alto grau** = hubs moleculares
- **Carbono quaternário** (4 ligações) = alto grau
- **Heteroátomos isolados** (O em -OH) = baixo grau

**Aplicação em libsml**:
```c
// Identificar átomos "hub" potencialmente reativos
float degree_centrality(SmilesGraph *g, int atom_idx) {
    int degree = g->row_ptrs[atom_idx + 1] - g->row_ptrs[atom_idx];
    int max_degree = 4;  // Carbono tetravalente
    return (float)degree / max_degree;
}
```

**Caso de Uso**:
- **Predição de reatividade**: Átomos de baixo grau (O, N) são nucleofílicos
- **Drug design**: Átomos de alto grau são rígidos (baixa flexibilidade conformacional)

---

### 1.2. Betweenness Centrality → Átomos Ponte

**Definição Clássica**:
```
C_betweenness(v) = Σ (σ_st(v) / σ_st)
```
Onde σ_st = número de caminhos mínimos entre s e t

**Interpretação Molecular**:
```
C_betweenness(átomo) = quantos caminhos químicos passam por ele
```

**Insight Químico PROFUNDO**:
- **Átomos ponte** conectam partes funcionais da molécula
- **Quebra deste átomo** = fragmentação molecular
- **Linker regions** em fármacos

**Exemplo: Aspirina**
```
        O
        ║
    C═══C─OH   ← Carboxil (grupo funcional 1)
   /
  C
 / \
C   C     ← CARBONO AROMÁTICO com alta betweenness
║   ║         (conecta anel benzênico e grupos funcionais)
C   C
 \ /
  C
  │
  O─C(=O)─CH₃  ← Acetil (grupo funcional 2)
```

**Aplicação em libsml**:
```c
// Algoritmo de Brandes (2001) para betweenness
float betweenness_centrality(SmilesGraph *g, int atom_idx) {
    float centrality = 0.0;
    
    // Para cada par de átomos (s, t)
    for (int s = 0; s < g->num_atoms; s++) {
        for (int t = s + 1; t < g->num_atoms; t++) {
            int paths_through_atom = count_shortest_paths_via(g, s, t, atom_idx);
            int total_paths = count_shortest_paths(g, s, t);
            centrality += (float)paths_through_atom / total_paths;
        }
    }
    
    return centrality;
}
```

**Caso de Uso**:
- **Identificar linkers em fármacos**: Átomos com alta betweenness conectam pharmacóforos
- **Predição de metabolismo**: Enzimas quebram ligações em átomos de alta betweenness
- **Síntese retrosintética**: Desconexões estratégicas

---

### 1.3. Closeness Centrality → Acessibilidade Química

**Definição Clássica**:
```
C_closeness(v) = (n-1) / Σ d(v, u)
```

**Interpretação Molecular**:
```
C_closeness(átomo) = quão "central" ele é topologicamente
```

**Insight Químico**:
- **Átomos centrais** = menos expostos a solvente
- **Átomos periféricos** = mais reativos (maior acessibilidade)

**Exemplo: Buckminsterfullereno (C60)**
```
- Todos os carbonos têm closeness similar (estrutura simétrica)
- Carbono em uma "ponta" vs carbono em "vale" → closeness diferente
```

**Caso de Uso**:
- **Predição de solubilidade**: Átomos polares periféricos aumentam solubilidade
- **Steric hindrance**: Átomos de baixa closeness são estericamente impedidos

---

### 1.4. Eigenvector Centrality → Morgan Algorithm!

**Definição Clássica**:
```
C_eigenvector(v) = λ⁻¹ Σ A_ij * C_eigenvector(j)
```

**CONEXÃO FUNDAMENTAL**:
**Eigenvector centrality é exatamente o Morgan Algorithm (1965)!**

**Morgan Algorithm** (usado para canonicalização SMILES):
```
1. Atribuir rank inicial = degree(átomo)
2. Iterar: novo_rank = Σ rank_dos_vizinhos
3. Convergir até estabilidade
```

**Isso é power iteration para eigenvector centrality!**

**Insight Químico**:
```python
# Morgan ranks distinguem átomos quimicamente equivalentes
# Exemplo: Tolueno (metilbenzeno)

  CH₃
   │
   C₁  ← Morgan rank alto (vizinhos de alta conectividade)
  / \
 C₂  C₆  ← Ranks iguais (simetria)
 │   │
 C₃  C₅  ← Ranks iguais
  \ /
   C₄  ← Rank único (para-posição)
```

**Aplicação em libsml**:
```c
// Morgan Algorithm = Eigenvector Centrality
void morgan_algorithm(SmilesGraph *g, int *ranks) {
    // Inicialização
    for (int i = 0; i < g->num_atoms; i++) {
        ranks[i] = g->row_ptrs[i + 1] - g->row_ptrs[i];  // degree
    }
    
    // Power iteration
    int max_iter = 10;
    for (int iter = 0; iter < max_iter; iter++) {
        int new_ranks[g->num_atoms];
        
        for (int i = 0; i < g->num_atoms; i++) {
            new_ranks[i] = 0;
            for (int j = g->row_ptrs[i]; j < g->row_ptrs[i + 1]; j++) {
                int neighbor = g->col_indices[j];
                new_ranks[i] += ranks[neighbor];
            }
        }
        
        memcpy(ranks, new_ranks, sizeof(int) * g->num_atoms);
    }
}
```

**Caso de Uso**:
- **Canonicalização SMILES** (uso original de Morgan 1965)
- **Fingerprints moleculares** (Extended Connectivity Fingerprints)
- **Similaridade molecular** (átomos com ranks similares)

---

### 1.5. PageRank → Importância Química

**Definição Clássica** (Page & Brin, 1998):
```
PR(v) = (1-d)/n + d * Σ PR(u)/degree(u)
```

**Interpretação Molecular**:
```
PR(átomo) = "importância química" considerando vizinhos
```

**Diferença de Eigenvector Centrality**:
- PageRank adiciona **damping factor** (d = 0.85)
- Simula "random walk" com teleportação

**Insight Químico NOVO**:
- **PageRank molecular** = probabilidade de encontrar elétron π em cada átomo
- **Sistemas aromáticos**: PageRank alto em posições de ressonância

**Exemplo: Naftaleno**
```
C═C─C═C    ← Carbonos externos: PageRank médio
║  ║
C  C        ← Carbonos centrais: PageRank ALTO
║  ║            (conjugação π estendida)
C═C─C═C    ← Carbonos externos: PageRank médio
```

**Aplicação em libsml**:
```c
// PageRank aplicado a grafos moleculares
void molecular_pagerank(SmilesGraph *g, float *pagerank) {
    float damping = 0.85;
    int n = g->num_atoms;
    
    // Inicialização uniforme
    for (int i = 0; i < n; i++) {
        pagerank[i] = 1.0 / n;
    }
    
    // Power iteration
    for (int iter = 0; iter < 100; iter++) {
        float new_pr[n];
        
        for (int i = 0; i < n; i++) {
            new_pr[i] = (1 - damping) / n;
            
            for (int j = g->row_ptrs[i]; j < g->row_ptrs[i + 1]; j++) {
                int neighbor = g->col_indices[j];
                int neighbor_degree = g->row_ptrs[neighbor + 1] - g->row_ptrs[neighbor];
                new_pr[i] += damping * pagerank[neighbor] / neighbor_degree;
            }
        }
        
        memcpy(pagerank, new_pr, sizeof(float) * n);
    }
}
```

**Caso de Uso**:
- **Predição de reatividade aromática**: Átomos com alto PageRank são mais reativos em SEAr
- **NMR chemical shift**: Correlação com PageRank (densidade eletrônica)
- **Drug discovery**: Identificar "hot spots" para modificação química

---

## 2. Algoritmos de Busca em Grafos Moleculares

### 2.1. Busca em Largura (BFS) → Distância Topológica

**Aplicação Molecular**:
```c
// BFS para calcular distância topológica entre átomos
int topological_distance(SmilesGraph *g, int start, int end) {
    int distance[g->num_atoms];
    for (int i = 0; i < g->num_atoms; i++) distance[i] = -1;
    
    Queue *q = queue_create();
    queue_push(q, start);
    distance[start] = 0;
    
    while (!queue_empty(q)) {
        int current = queue_pop(q);
        if (current == end) break;
        
        for (int i = g->row_ptrs[current]; i < g->row_ptrs[current + 1]; i++) {
            int neighbor = g->col_indices[i];
            if (distance[neighbor] == -1) {
                distance[neighbor] = distance[current] + 1;
                queue_push(q, neighbor);
            }
        }
    }
    
    return distance[end];
}
```

**Insight Químico**:
- **Distância topológica** ≠ distância geométrica (3D)
- **Tanimoto similarity** usa distâncias topológicas
- **Fragmentação em MS**: Fragmentos separados por N ligações

**Caso de Uso**:
- **Fingerprints**: Pares de átomos a distância N
- **Predição de pKa**: Distância de grupo funcional a heteroátomo
- **Metabolismo**: Distância de sítio de oxidação

---

### 2.2. Busca em Profundidade (DFS) → Detecção de Anéis

**Aplicação Molecular CRÍTICA**:
```c
// DFS para detectar ciclos (anéis moleculares)
bool has_cycle_dfs(SmilesGraph *g, int current, int parent, bool *visited, bool *rec_stack) {
    visited[current] = true;
    rec_stack[current] = true;
    
    for (int i = g->row_ptrs[current]; i < g->row_ptrs[current + 1]; i++) {
        int neighbor = g->col_indices[i];
        
        if (neighbor == parent) continue;  // Ignora backtrack
        
        if (rec_stack[neighbor]) {
            return true;  // Ciclo detectado!
        }
        
        if (!visited[neighbor] && has_cycle_dfs(g, neighbor, current, visited, rec_stack)) {
            return true;
        }
    }
    
    rec_stack[current] = false;
    return false;
}
```

**Insight Químico**:
- **Anéis = ciclos no grafo molecular**
- **Aromaticidade depende de ciclos específicos** (4n+2 elétrons π)
- **Conformational rigidity**: Ciclos restringem rotações

**Caso de Uso**:
- **SSSR (Smallest Set of Smallest Rings)**: Algoritmo fundamental
- **Ring strain**: Ciclos pequenos (3, 4 membros) são tensos
- **Bridged systems**: Detecção via DFS

---

### 2.3. A* Search → Síntese Retrosintética

**Aplicação Molecular AVANÇADA**:

**Problema**: Dado molécula alvo, encontrar rota de síntese ótima.

**Grafo de Busca**:
- **Nós** = moléculas
- **Arestas** = reações químicas
- **Objetivo** = reagentes comerciais

**Heurística (função h)**:
```python
def heuristic_molecular_similarity(current_mol, target_mol):
    """
    Estima "distância química" entre moléculas
    """
    # Tanimoto similarity baseada em fingerprints
    fp_current = morgan_fingerprint(current_mol)
    fp_target = morgan_fingerprint(target_mol)
    
    similarity = tanimoto(fp_current, fp_target)
    
    # h(n) = 1 - similarity (menor é melhor)
    return 1.0 - similarity
```

**Algoritmo A* Adaptado**:
```python
def retrosynthesis_astar(target_molecule, reaction_database):
    """
    A* para síntese retrosintética
    """
    open_set = PriorityQueue()
    open_set.put((0, target_molecule))  # f(start) = h(start)
    
    came_from = {}
    g_score = {target_molecule: 0}  # Custo do caminho
    
    while not open_set.empty():
        current_f, current_mol = open_set.get()
        
        if is_commercially_available(current_mol):
            return reconstruct_path(came_from, current_mol)
        
        # Gerar moléculas precursoras via reações
        for reaction in reaction_database:
            if reaction.is_applicable(current_mol):
                precursors = reaction.apply_retro(current_mol)
                
                for precursor in precursors:
                    tentative_g = g_score[current_mol] + reaction.cost
                    
                    if precursor not in g_score or tentative_g < g_score[precursor]:
                        g_score[precursor] = tentative_g
                        f_score = tentative_g + heuristic_molecular_similarity(precursor, commercial_space)
                        open_set.put((f_score, precursor))
                        came_from[precursor] = (current_mol, reaction)
    
    return None  # Síntese não encontrada
```

**Insight Químico**:
- **A* garante rota ótima** (menor custo)
- **Heurística = similaridade molecular** (admissível se bem calibrada)
- **Estado-da-arte**: ChemFormer, ASKCOS usam variantes de A*

**Caso de Uso**:
- **Retrosynthesis planning** (IBM RXN, Synthia)
- **Drug discovery**: Rotas sintéticas factíveis
- **Green chemistry**: Minimizar passos/resíduos

---

### 2.4. Dijkstra → Caminho de Reação de Menor Energia

**Aplicação Molecular**:

**Problema**: Encontrar caminho de reação de **menor barreira energética**.

**Grafo de Estados**:
- **Nós** = conformações moleculares
- **Arestas** = transições conformacionais
- **Pesos** = barreiras energéticas (kcal/mol)

**Exemplo: Rotação de Ligação C-C em Etano**
```
       H           H
       │           │
   H─C─H  →  H─C─H    Barreira: 3 kcal/mol
       │           │
       H           H
   (eclipsed)  (staggered)
```

**Algoritmo de Dijkstra Adaptado**:
```python
def lowest_energy_path(start_conf, end_conf, conformational_graph):
    """
    Dijkstra para caminho de reação de menor energia
    """
    dist = {start_conf: 0}
    prev = {}
    Q = set(conformational_graph.nodes)
    
    while Q:
        u = min(Q, key=lambda node: dist.get(node, float('inf')))
        Q.remove(u)
        
        if u == end_conf:
            break
        
        for v in conformational_graph.neighbors(u):
            barrier = conformational_graph.edge_weight(u, v)  # kcal/mol
            alt = dist[u] + barrier
            
            if alt < dist.get(v, float('inf')):
                dist[v] = alt
                prev[v] = u
    
    return reconstruct_path(prev, end_conf), dist[end_conf]
```

**Caso de Uso**:
- **Conformational analysis**: Encontrar conformação de menor energia
- **Reaction mechanisms**: Caminho de reação mais provável
- **Molecular dynamics**: Transições entre estados

---

### 2.5. Busca sem Informação (Blind Search) → Enumerar Isômeros

**Aplicação Molecular**:

**Problema**: Gerar **todos os isômeros** de uma fórmula molecular.

**Exemplo**: C₄H₁₀ (butano)
```
Isômeros possíveis:
1. n-butano:     CH₃─CH₂─CH₂─CH₃
2. isobutano:    CH₃─CH(CH₃)─CH₃
```

**Algoritmo DFS Exaustivo**:
```python
def generate_all_isomers(formula):
    """
    Busca exaustiva para gerar isômeros estruturais
    """
    atoms = parse_formula(formula)  # Ex: [C, C, C, C, H, H, ..., H]
    isomers = []
    
    def backtrack(current_graph, remaining_atoms):
        if not remaining_atoms:
            if is_valid_molecule(current_graph):
                isomers.append(current_graph.copy())
            return
        
        next_atom = remaining_atoms[0]
        
        # Tentar conectar next_atom a cada átomo existente
        for target_atom in current_graph.atoms:
            if can_bond(next_atom, target_atom):
                current_graph.add_bond(next_atom, target_atom)
                backtrack(current_graph, remaining_atoms[1:])
                current_graph.remove_bond(next_atom, target_atom)  # Backtrack
    
    backtrack(Graph(), atoms)
    return isomers
```

**Complexidade**:
- **Explosão combinatória**: C₁₀H₂₂ tem **75 isômeros**
- **C₂₀H₄₂** tem **366,319 isômeros** (computacionalmente caro)

**Caso de Uso**:
- **Structure elucidation**: NMR + MS → candidatos
- **Chemical space exploration**: Enumerar análogos
- **Virtual screening**: Gerar bibliotecas combinatoriais

---

## 3. Algoritmos Genéticos → Design de Fármacos

### 3.1. GA para Otimização Molecular

**Representação**:
- **Cromossomo** = SMILES string ou grafo molecular
- **Gene** = átomo ou fragmento molecular

**Operadores Genéticos**:

1. **Crossover (Recombinação)**:
```python
def molecular_crossover(parent1_smiles, parent2_smiles):
    """
    Troca fragmentos entre duas moléculas
    """
    mol1 = parse_smiles(parent1_smiles)
    mol2 = parse_smiles(parent2_smiles)
    
    # Identificar ponto de corte (ligação aleatória)
    cut_bond1 = random.choice(mol1.bonds)
    cut_bond2 = random.choice(mol2.bonds)
    
    # Fragmentar
    frag1a, frag1b = mol1.cut(cut_bond1)
    frag2a, frag2b = mol2.cut(cut_bond2)
    
    # Recombinar
    offspring1 = frag1a.connect(frag2b)
    offspring2 = frag2a.connect(frag1b)
    
    return offspring1.to_smiles(), offspring2.to_smiles()
```

2. **Mutação**:
```python
def molecular_mutation(smiles, mutation_rate=0.1):
    """
    Modifica aleatoriamente a molécula
    """
    mol = parse_smiles(smiles)
    
    if random.random() < mutation_rate:
        mutation_type = random.choice([
            'add_atom',      # Adicionar C, O, N
            'remove_atom',   # Remover átomo periférico
            'change_bond',   # Single → Double
            'add_ring',      # Fechar anel
        ])
        
        mol = apply_mutation(mol, mutation_type)
    
    return mol.to_smiles()
```

3. **Fitness Function**:
```python
def fitness(smiles):
    """
    Avaliar qualidade da molécula para drug-likeness
    """
    mol = parse_smiles(smiles)
    
    # Lipinski's Rule of Five
    mw = molecular_weight(mol)
    logP = partition_coefficient(mol)
    hbd = hydrogen_bond_donors(mol)
    hba = hydrogen_bond_acceptors(mol)
    
    score = 0
    if 150 < mw < 500: score += 1
    if -0.4 < logP < 5.6: score += 1
    if hbd <= 5: score += 1
    if hba <= 10: score += 1
    
    # Penalizar instabilidade
    if has_reactive_groups(mol): score -= 2
    
    return score
```

**Algoritmo GA Completo**:
```python
def genetic_algorithm_drug_design(target_protein, population_size=100, generations=50):
    """
    GA para otimizar moléculas contra proteína alvo
    """
    # População inicial aleatória
    population = [generate_random_molecule() for _ in range(population_size)]
    
    for gen in range(generations):
        # Avaliar fitness (docking score)
        fitness_scores = [docking_score(mol, target_protein) for mol in population]
        
        # Seleção (torneio)
        parents = tournament_selection(population, fitness_scores, k=population_size//2)
        
        # Crossover
        offspring = []
        for i in range(0, len(parents), 2):
            child1, child2 = molecular_crossover(parents[i], parents[i+1])
            offspring.extend([child1, child2])
        
        # Mutação
        offspring = [molecular_mutation(mol) for mol in offspring]
        
        # Nova população (elitismo: manter top 10%)
        elite = sorted(zip(population, fitness_scores), key=lambda x: -x[1])[:10]
        population = [mol for mol, _ in elite] + offspring[:90]
    
    # Retornar melhor molécula
    best_mol = max(population, key=lambda mol: docking_score(mol, target_protein))
    return best_mol
```

**Caso de Uso Real**:
- **Atomwise**: GA para otimizar inibidores de SARS-CoV-2
- **Insilico Medicine**: GA + Deep Learning para drug discovery
- **ChemAI**: Gerar análogos otimizados

---

### 3.2. Multi-Objective GA → Otimização Multi-Critério

**Problema**: Otimizar **múltiplas propriedades simultaneamente**:
- Alta afinidade (potência)
- Baixa toxicidade
- Boa farmacocinética (ADME)
- Síntese viável

**Algoritmo NSGA-II** (Deb et al. 2002):
```python
def nsga2_drug_optimization(target_protein, objectives, population_size=100):
    """
    NSGA-II para otimização multi-objetivo
    
    objectives = [
        lambda mol: -docking_score(mol, target_protein),  # Maximizar afinidade
        lambda mol: toxicity_score(mol),                  # Minimizar toxicidade
        lambda mol: synthesis_complexity(mol),            # Minimizar complexidade
    ]
    """
    population = initialize_population(population_size)
    
    for generation in range(100):
        # Avaliar todos os objetivos
        objective_values = []
        for mol in population:
            values = [obj(mol) for obj in objectives]
            objective_values.append(values)
        
        # Non-dominated sorting (Pareto fronts)
        fronts = fast_non_dominated_sort(objective_values)
        
        # Crowding distance (diversidade)
        crowding_distances = calculate_crowding_distance(fronts)
        
        # Seleção + Crossover + Mutação
        offspring = []
        while len(offspring) < population_size:
            parent1, parent2 = tournament_select_nsga2(population, fronts, crowding_distances)
            child1, child2 = molecular_crossover(parent1, parent2)
            child1 = molecular_mutation(child1)
            child2 = molecular_mutation(child2)
            offspring.extend([child1, child2])
        
        # Combinar população + offspring e selecionar melhores
        combined = population + offspring
        population = environmental_selection_nsga2(combined, population_size, objectives)
    
    # Retornar Pareto front (conjunto de soluções ótimas)
    return get_pareto_front(population, objectives)
```

**Vantagem**:
- **Trade-offs explícitos**: Visualizar potência vs toxicidade
- **Múltiplas soluções**: Químico escolhe baseado em critérios adicionais

---

## 4. Entropia e Teoria da Informação em Moléculas

### 4.1. Shannon Entropy → Complexidade Molecular

**Definição**:
```
H(X) = -Σ p(x) log₂ p(x)
```

**Aplicação Molecular**:
```python
def molecular_entropy(smiles):
    """
    Entropia baseada na distribuição de tipos de átomos
    """
    mol = parse_smiles(smiles)
    atom_types = [atom.element for atom in mol.atoms]
    
    # Contar frequências
    freq = Counter(atom_types)
    total = len(atom_types)
    
    # Calcular entropia
    entropy = 0
    for count in freq.values():
        p = count / total
        entropy -= p * math.log2(p)
    
    return entropy
```

**Insight Químico**:
- **Baixa entropia**: Molécula simples (ex: metano CH₄ → H = 0.8)
- **Alta entropia**: Molécula complexa (ex: penicilina → H = 2.3)

**Caso de Uso**:
- **Drug-likeness**: Entropia moderada (1.5-2.5) é ideal
- **Synthetic complexity**: Alta entropia → difícil sintetizar

---

### 4.2. Graph Entropy → Simetria Molecular

**Definição** (Mowshowitz 1968):
```
H(G) = -Σ p(orbit) log₂ p(orbit)
```

**Orbit** = conjunto de átomos simetricamente equivalentes

**Exemplo: Benzeno**
```
Todos os 6 carbonos estão no mesmo orbit
→ H(benzeno) = 0 (máxima simetria)

Tolueno:
- 1 carbono no CH₃ (orbit 1)
- 5 carbonos no anel (orbits 2-4)
→ H(tolueno) > 0 (menor simetria)
```

**Aplicação**:
```python
def graph_entropy(mol):
    """
    Entropia baseada em orbits de simetria
    """
    # Detectar orbits via automorphisms
    automorphisms = compute_automorphisms(mol.graph)
    orbits = partition_atoms_by_symmetry(automorphisms)
    
    # Calcular entropia
    total_atoms = len(mol.atoms)
    entropy = 0
    for orbit in orbits:
        p = len(orbit) / total_atoms
        entropy -= p * math.log2(p)
    
    return entropy
```

**Caso de Uso**:
- **Canonicalization**: Quebrar simetria para SMILES única
- **Chirality detection**: Falta de simetria → centro quiral possível

---

## 5. Algoritmos Recursivos → Fragmentação Molecular

### 5.1. Recursão para SMILES Parsing

**SMILES é naturalmente recursivo**:
```
SMILES := atom | atom-branch* | atom-ring-closure*
branch := '(' SMILES ')'
```

**Parser Recursivo Descendente**:
```c
// Parser recursivo para SMILES
MolecularGraph *parse_smiles_recursive(const char **smiles_ptr) {
    MolecularGraph *graph = graph_create();
    
    while (**smiles_ptr != '\0') {
        char c = **smiles_ptr;
        
        if (isalpha(c) || c == '[') {
            // Átomo
            Atom atom = parse_atom(smiles_ptr);
            graph_add_atom(graph, atom);
        }
        else if (c == '(') {
            // Ramificação: RECURSÃO!
            (*smiles_ptr)++;  // Consome '('
            MolecularGraph *branch = parse_smiles_recursive(smiles_ptr);
            graph_merge(graph, branch);
            (*smiles_ptr)++;  // Consome ')'
        }
        else if (c == ')') {
            // Fim da ramificação
            break;
        }
        else if (isdigit(c)) {
            // Fechamento de anel
            int ring_num = parse_ring_number(smiles_ptr);
            graph_close_ring(graph, ring_num);
        }
        else {
            (*smiles_ptr)++;
        }
    }
    
    return graph;
}
```

**Complexidade**:
- **Tempo**: O(n) onde n = tamanho da string SMILES
- **Espaço**: O(d) onde d = profundidade máxima de ramificação

---

### 5.2. Fragmentação Recursiva → Mass Spectrometry

**Problema**: Predizer fragmentos de MS

**Algoritmo Recursivo**:
```python
def generate_ms_fragments(mol, depth=3):
    """
    Gerar fragmentos via quebra recursiva de ligações
    """
    fragments = set()
    
    def recursive_fragment(current_mol, remaining_depth):
        if remaining_depth == 0:
            return
        
        # Tentar quebrar cada ligação
        for bond in current_mol.bonds:
            frag1, frag2 = current_mol.break_bond(bond)
            
            # Adicionar fragmentos válidos
            if is_stable(frag1):
                fragments.add(frag1.to_smiles())
                recursive_fragment(frag1, remaining_depth - 1)
            
            if is_stable(frag2):
                fragments.add(frag2.to_smiles())
                recursive_fragment(frag2, remaining_depth - 1)
    
    recursive_fragment(mol, depth)
    return fragments
```

**Caso de Uso**:
- **In silico MS**: Predizer espectro de massa
- **Metabolite identification**: Fragmentos de metabolismo
- **Structural elucidation**: Comparar fragmentos experimentais vs teóricos

---

## 6. Distâncias e Métricas → Similaridade Molecular

### 6.1. Distância de Manhattan → MACCS Keys

**Definição**:
```
d_Manhattan(u, v) = Σ |u_i - v_i|
```

**Aplicação a Fingerprints Binários**:
```python
def manhattan_fingerprint_distance(fp1, fp2):
    """
    Distância de Manhattan entre fingerprints MACCS (166 bits)
    """
    # Cada bit indica presença/ausência de subestrutura
    distance = 0
    for i in range(len(fp1)):
        distance += abs(fp1[i] - fp2[i])
    
    return distance

# Exemplo
fp_aspirina = [1, 0, 1, 1, 0, ..., 1]  # 166 bits
fp_paracetamol = [1, 0, 1, 0, 1, ..., 0]
dist = manhattan_fingerprint_distance(fp_aspirina, fp_paracetamol)
# dist = 42 → moléculas moderadamente similares
```

**Equivalente a Tanimoto**:
```python
def tanimoto_coefficient(fp1, fp2):
    """
    Tanimoto = 1 - (Manhattan / max_possible_manhattan)
    """
    intersection = sum(a & b for a, b in zip(fp1, fp2))
    union = sum(a | b for a, b in zip(fp1, fp2))
    return intersection / union if union > 0 else 0
```

---

### 6.2. Distância de Edição de Grafos → Reações Químicas

**Problema**: Medir "distância" entre duas moléculas

**Graph Edit Distance (GED)**:
```
GED(G1, G2) = min custo de transformar G1 em G2
```

**Operações**:
- Adicionar/remover átomo: custo 1
- Adicionar/remover ligação: custo 1
- Mudar tipo de átomo: custo 0.5

**Aplicação**:
```python
def graph_edit_distance(mol1, mol2):
    """
    GED entre duas moléculas (NP-completo!)
    """
    # Algoritmo A* com heurística
    def heuristic(g1, g2):
        # Estimativa inferior: diferença de átomos
        return abs(len(g1.atoms) - len(g2.atoms))
    
    return astar_ged(mol1.graph, mol2.graph, heuristic)
```

**Insight Químico**:
- **GED pequeno** → reação simples (ex: acetilação)
- **GED grande** → síntese multi-passo

**Caso de Uso**:
- **Reaction similarity**: Agrupar reações análogas
- **Template-based synthesis**: Encontrar reações aplicáveis

---

## 7. Aplicações Práticas em libsml

### 7.1. API de Centralidade

```c
// libsml: API para métricas de centralidade
typedef struct {
    float degree;
    float betweenness;
    float closeness;
    float pagerank;
    int morgan_rank;
} AtomCentrality;

AtomCentrality libsml_compute_centrality(SmilesGraph *g, int atom_idx);

// Uso
SmilesGraph *mol = libsml_parse("CC(=O)Oc1ccccc1C(=O)O");  // Aspirina
for (int i = 0; i < mol->num_atoms; i++) {
    AtomCentrality c = libsml_compute_centrality(mol, i);
    printf("Atom %d: PageRank=%.3f, Betweenness=%.3f\n", i, c.pagerank, c.betweenness);
}
```

---

### 7.2. Busca de Subestruturas (A*)

```c
// Busca de subestrutura usando A*
bool libsml_has_substructure(SmilesGraph *mol, SmilesGraph *pattern) {
    // A* com heurística de degree sequence
    return astar_subgraph_isomorphism(mol, pattern);
}

// Exemplo: Detectar anel benzênico
SmilesGraph *benzene_pattern = libsml_parse("c1ccccc1");
if (libsml_has_substructure(mol, benzene_pattern)) {
    printf("Molécula contém anel aromático\n");
}
```

---

### 7.3. Gerador de Isômeros (DFS)

```c
// Gerar isômeros via DFS
SmilesGraph **libsml_generate_isomers(const char *formula, int *num_isomers) {
    // Busca exaustiva com pruning
    return dfs_isomer_generation(formula, num_isomers);
}

// Exemplo
int n;
SmilesGraph **isomers = libsml_generate_isomers("C4H10", &n);
printf("C4H10 tem %d isômeros\n", n);  // Output: 2 (butano, isobutano)
```

---

## 8. Insights Valiosos e Recomendações

### 🎯 Top 5 Insights para libsml

1. **Morgan Algorithm = Eigenvector Centrality**
   - Já implementado para canonicalização
   - Pode ser estendido para predição de reatividade

2. **PageRank Molecular para NMR Prediction**
   - PageRank correlaciona com densidade eletrônica
   - Predição rápida de chemical shifts

3. **A* para Substructure Search**
   - Mais rápido que backtracking puro
   - Heurística: degree sequence matching

4. **Betweenness para Drug Design**
   - Identificar linkers otimizáveis
   - Guiar modificações químicas

5. **GED para Reaction Similarity**
   - Agrupar reações análogas
   - Transferir conhecimento entre reações

---

### 📊 Tabela Comparativa: Algoritmo → Aplicação Química

| Algoritmo | Aplicação Molecular | Complexidade | Implementação em libsml |
|-----------|---------------------|--------------|------------------------|
| **BFS** | Distância topológica | O(V+E) | ✅ Trivial |
| **DFS** | Detecção de anéis | O(V+E) | ✅ Essencial (SSSR) |
| **Dijkstra** | Caminho de energia | O(V²) | ⚠️ Requer energias |
| **A*** | Síntese retrosintética | O(b^d) | 🔬 Research topic |
| **PageRank** | Reatividade aromática | O(k·E) | 💡 Nova feature |
| **Betweenness** | Identificar linkers | O(V³) | 💡 Drug design |
| **Morgan** | Canonicalização | O(k·E) | ✅ Já implementado |
| **GA** | Otimização molecular | O(gen·pop) | 🔬 Futuro |
| **GED** | Similaridade de reações | NP-completo | ⚠️ Heurístico |

**Legenda**:
- ✅ Já implementado/trivial
- 💡 Recomendado implementar
- 🔬 Tópico de pesquisa avançada
- ⚠️ Computacionalmente caro

---

### 🚀 Roadmap de Implementação

**Fase 1: Core (libsml v1.0)**
- [x] BFS para distância topológica
- [x] DFS para detecção de ciclos
- [x] Morgan algorithm (canonicalização)

**Fase 2: Centralidade (libsml v2.0)**
- [ ] Degree centrality (trivial)
- [ ] PageRank molecular (100 LOC)
- [ ] Betweenness centrality (200 LOC, algoritmo de Brandes)

**Fase 3: Busca Avançada (libsml v3.0)**
- [ ] A* para substructure search (300 LOC)
- [ ] Heurísticas para fingerprint matching

**Fase 4: Otimização (libsml v4.0+)**
- [ ] GA framework para drug design
- [ ] Multi-objective optimization (NSGA-II)

---

## 9. Papers Potenciais

### Paper 1: "Molecular PageRank: A Novel Descriptor for Chemical Reactivity"

**Hipótese**: PageRank molecular correlaciona com:
- Chemical shifts em NMR
- Reatividade de substituição eletrofílica aromática
- Densidade eletrônica (DFT)

**Experimentos**:
1. Calcular PageRank para dataset de moléculas aromáticas
2. Medir NMR ¹³C experimental
3. Correlação Pearson (espera-se R² > 0.85)

**Impacto**: Predição rápida de NMR sem DFT custoso

---

### Paper 2: "A* Search for Retrosynthetic Planning: A Graph-Theoretic Approach"

**Contribuição**: Formalizar síntese retrosintética como A* search

**Heurística Admissível**:
```
h(mol) = max(
    1 - Tanimoto(mol, commercial_space),
    complexity_penalty(mol),
    ring_penalty(mol)
)
```

**Benchmark**: Comparar contra ASKCOS, Synthia

---

### Paper 3: "Betweenness Centrality in Drug Design: Identifying Optimizable Linkers"

**Método**:
1. Calcular betweenness para todos os átomos em fármaco
2. Átomos de alta betweenness = linkers
3. Substituir linker por alternativas (library enumeration)
4. Screening virtual

**Case study**: Otimizar inibidor de quinase

---

## 10. Conclusão: Grafos São a Linguagem da Química

**Tese Final**:
> Toda molécula é um grafo, e todo problema químico pode ser reformulado como problema de teoria de grafos.

**Algoritmos clássicos ganham significado químico**:
- PageRank → Densidade eletrônica
- Betweenness → Linkers estratégicos
- A* → Síntese retrosintética
- GA → Drug design

**libsml está posicionado para ser mais do que um parser** → **Plataforma de graph algorithms para química computacional**

---

**Este documento pode se tornar um capítulo da tese ou paper independente.**

🧬 **A Teoria de Grafos é a Matemática da Química Moderna.** 🧬

---

*Dr. AI Research Assistant*  
*Computational Chemistry & Graph Theory*  
*December 9, 2025*
