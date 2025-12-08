# Estado da Arte em Parsing SMILES

> Baseado em revisão sistemática de literatura (SLR) realizada em dezembro de 2025

## Visão Geral

Este documento sintetiza o estado da arte em parsing de notação SMILES, estruturas de dados para grafos moleculares e algoritmos de quimioinformática. O objetivo é informar decisões arquiteturais da libsml.

---

## 1. Toolkits Existentes

### RDKit (C++14/17)

**Arquitetura**:
- Modelo orientado a objetos (classes `Atom`, `Bond`, `Molecule`)
- Dependências: Boost, CMake, Eigen
- Parser: LALR(1) baseado em Bison

**Performance**:
- Throughput: 10k-50k moléculas/segundo/core
- Memory: ~100-200 bytes por átomo (overhead de objetos)
- Alocação: Fragmentação de heap via milhões de `new`/`malloc`

**Limitações**:
- Não portável para embedded systems
- Complexidade de integração (C++ templates, Boost)
- Cache misses frequentes (dados não-contíguos)

### OpenBabel (C++11)

**Características**:
- Versatilidade excepcional (100+ formatos químicos)
- Arquitetura de plugins
- Dependências: libxml2, CMake

**Problemas Conhecidos**:
- Memory leaks em processos long-running
- Overhead similar ao RDKit
- Semântica complexa de ownership

### ChemCore (Rust)

**Inovações**:
- Data-Oriented Design
- Zero-copy parsing
- Benchmarks: **4× mais rápido** que RDKit

**Insight**: Confirma viabilidade de abordagem data-oriented.

---

## 2. Teoria de Linguagens Formais

### Classificação de SMILES na Hierarquia de Chomsky

```
Hierarquia:
├── Regular (FSA)          ❌ Insuficiente (não trata ramificações)
├── Context-Free (PDA)     ✅ Adequada (ramificações via pilha)
├── Context-Sensitive      ⚠️  Anéis (tratados semanticamente)
└── Recursively Enumerable
```

### Estratégias de Parsing

#### Recursive Descent

**Pros**:
- Mapeamento direto gramática → funções C
- Código intuitivo e manutenível

**Cons**:
- Stack overflow em strings patológicas
- Limite de recursão (típico ~1000 níveis)

**Complexidade**: $O(n)$ (linear na entrada)

#### Shunting Yard (Dijkstra)

**Adaptação para SMILES**:
- Átomos = operandos
- Ligações = operadores
- Parênteses = agrupamento

**Vantagens**:
- Implementação iterativa (sem recursão)
- Duas pilhas (operadores/operandos)
- Conversão para sequência postfix de operações de grafo

**Complexidade**: $O(n)$ garantido

### Tokenização: DFA (Deterministic Finite Automaton)

**Design**:
```
Estado: INICIAL
  'C' → POTENTIAL_ALIPHATIC
    'l' → emit(ELEM_Cl), INICIAL
    '(' → emit(ELEM_C), BRANCH_START
  '[' → BRACKET_OPEN
```

**Zero-Copy**:
- Não alocar strings para tokens
- Retornar enum ou view (pointer + length)
- Operação $O(1)$ por caractere

---

## 3. Estruturas de Dados

### Comparação de Representações

| Formato | Acesso | Memória | Cache | Mutabilidade | SMILES |
|---------|--------|---------|-------|--------------|--------|
| **Adjacency Matrix** | $O(1)$ | $O(V^2)$ | Médio | Alta | ❌ Pobre (grafos esparsos) |
| **Linked Adj. List** | $O(deg)$ | Médio | Baixo | Alta | ⚠️ Razoável (fácil construir, lento traversar) |
| **CSR (Flat Arrays)** | $O(deg)$ | $O(V+E)$ | Alto | Baixa | ✅ **Excelente** (ideal para grafos parseados) |

### Compressed Sparse Row (CSR)

**Estrutura**:
```c
typedef struct {
    int* offsets;       // Tamanho: num_atoms + 1
    int* adjacency;     // Tamanho: 2 * num_bonds
    uint8_t* bond_types;
} CSRGraph;
```

**Exemplo: Benzeno (C₆H₆)**
```
Átomos: 0-5 (6 átomos de carbono)
Ligações: 0-1, 1-2, 2-3, 3-4, 4-5, 5-0

offsets    = [0, 2, 4, 6, 8, 10, 12]
adjacency  = [1,5, 0,2, 1,3, 2,4, 3,5, 4,0]
bond_types = [AR,AR, AR,AR, AR,AR, AR,AR, AR,AR, AR,AR]
```

**Vantagens**:
- Dados contíguos (cache-friendly)
- Single allocation
- Compactação máxima (~4-8 bytes/átomo)

### Structure of Arrays (SoA)

**Separação Hot/Cold Data**:
```c
// Hot: Topologia (usado em travessias)
int* connectivity;

// Cold: Propriedades (usado esporadicamente)
uint8_t* atomic_numbers;
int8_t* formal_charges;
uint8_t* flags; // Aromatic, Chiral, etc.
```

**Benefício**: Algoritmos de percepção de anéis operam apenas em topologia, sem poluir cache.

---

## 4. Algoritmos de Quimioinformática

### Percepção de Anéis

**SSSR (Smallest Set of Smallest Rings)**:
- Objetivo: Encontrar Base de Ciclo Mínima (MCB)
- Algoritmo: BFS por átomo
- Complexidade: $O(V \cdot E)$ para grafos esparsos

**Validação (Característica de Euler)**:
$$R = E - V + 1$$
(Para grafo conexo único)

**Implementação C**:
1. Para cada átomo $v$, executar BFS
2. Se BFS encontra átomo visitado $u$ (não parent), ciclo detectado
3. Reconstruir caminho $v \rightarrow u$
4. Reter apenas ciclos primitivos

### Aromaticidade

**Regra de Hückel**:
$$\text{Aromático} \Leftrightarrow \text{ciclo planar com } 4n + 2 \text{ elétrons } \pi$$

**Tabela de Contribuições** (exemplos):
| Átomo | SMILES | Elétrons $\pi$ |
|-------|--------|----------------|
| Carbono sp² | `c` | 1 |
| Nitrogênio pirrol | `[nH]` | 2 |
| Nitrogênio piridina | `n` | 1 |
| Oxigênio furano | `o` | 2 |

**Kekulização**:
- Problema: Perfect Matching em grafo
- Solução: Backtracking (mais simples que Blossom para moléculas)

### Canonicalização (Morgan Algorithm)

**Procedimento**:
```
1. Invariante inicial: atomic_num + degree
2. Loop até convergência:
     Para cada átomo i:
       invariant[i] = sum(invariant[j] for j in neighbors(i))
3. Ordenar átomos por invariante
4. Usar ordem para travessia DFS canônica
```

**Complexidade**: $O(V \log V)$ (dominado pela ordenação)

**Desafio**: Grafos simétricos (ex.: Cubano) → Requer tie-breaking rules (CANGEN)

---

## 5. Hipergrafos e Química Quântica

### Motivação

Ligações multi-centro não são representáveis em grafos simples:
- Benzeno: 6 átomos compartilham nuvem eletrônica $\pi$
- Ligações metálicas: Deslocalização completa

### Representação Formal

**Hipergrafo**: $H = (V, E)$ onde $e \in E$ pode conectar $|e| > 2$ vértices.

**Exemplo (Benzeno)**:
```
V = {C₁, C₂, C₃, C₄, C₅, C₆}
E = {
  {C₁, C₂},        // Ligação σ
  {C₂, C₃},        // Ligação σ
  ...
  {C₁,C₂,C₃,C₄,C₅,C₆}  // Sistema π deslocalizado
}
```

### Abordagem Pragmática

**Para libsml v1.0**:
- Usar grafo simples com flag `AROMATIC`
- Compatibilidade com 99% dos algoritmos existentes

**Roadmap futuro**:
- v2.0: Suporte a hipergrafos para reações químicas
- Transformações: Reagentes → Produtos (multi-edge)

---

## 6. Benchmarks e Métricas

### Performance Targets

| Métrica | RDKit | OpenBabel | **libsml (Target)** |
|---------|-------|-----------|---------------------|
| Throughput | 10k-50k mol/s | ~20k mol/s | **> 1M mol/s** |
| Memory/átomo | 100-200 bytes | ~100 bytes | **4-8 bytes** |
| Dependencies | Boost, Eigen | libxml2 | **Zero** |
| Binary size | ~50 MB | ~20 MB | **< 100 KB** |
| Latency (benzeno) | ~20 μs | ~15 μs | **< 1 μs** |

### Footprint Comparison (Benzeno C₆H₆)

**RDKit**:
```
ROMol object: ~1200 bytes
- Vector<Atom*>: 6 * 64 bytes
- Map<int, Bond*>: overhead + 6 * 80 bytes
- String storage: nome, propriedades
```

**libsml (CSR)**:
```
Atoms: 6 * 4 bytes = 24 bytes
Bonds: 12 * 2 bytes = 24 bytes (bidirecionais)
Offsets: 7 * 4 bytes = 28 bytes
Total: 76 bytes (~15× menor)
```

---

## 7. Gaps Identificados

### O Que Falta no Ecossistema

1. **Biblioteca C Pura**: Não existe implementação ANSI C/C99 completa
2. **Zero Dependências**: Todas soluções atuais requerem frameworks
3. **Single-Header**: Filosofia stb não aplicada a cheminformatics
4. **Embedded-Ready**: Nenhuma solução viável para microcontroladores
5. **FFI-Friendly**: Binding complexo para Rust/Zig devido a C++ templates

### Oportunidades

**Casos de Uso Viabilizados**:
- Espectrometria de massa portátil (ARM Cortex-M)
- Drivers de kernel para hardware químico
- Pipelines HPC sem containerização
- Game engines com química procedural
- WASM para browsers (performance crítica)

---

## 8. Decisões Arquiteturais Recomendadas

### Para libsml

#### Parsing Strategy
**Escolha**: Shunting Yard adaptado
- Razão: Iterativo, $O(n)$ garantido, sem stack overflow
- Fallback: Recursive Descent para protótipo inicial (simplicidade)

#### Data Structure
**Escolha**: CSR + SoA hybrid
- Parsing: Dynamic arrays (como C++ vector, mas em C)
- Runtime: Freeze para CSR imutável
- Hot/Cold: Separar topologia de propriedades

#### Memory Management
**Escolha**: Arena Allocation
- API: Usuário fornece buffer ou usa malloc interno
- Mode: `no-malloc` para embedded (buffers stack)
- Cleanup: $O(1)$ reset

#### Tokenizer
**Escolha**: Hand-written DFA
- Zero-copy: Retornar enums, não strings
- Tabela de transição: Gerada por script Python (codegen)

#### Algorithms (MVP)
1. **Ring Perception**: BFS-based SSSR
2. **Aromaticity**: Hückel rule + valence table
3. **Canonicalization**: Morgan algorithm (basic)
4. **Validation**: Euler characteristic check

---

## 9. Referências Críticas

**Leitura Obrigatória**:

1. Weininger (1988): SMILES original paper
2. OpenSMILES (2016): Especificação formal
3. Berger et al. (2017): Cyclic invariants
4. Buluç et al. (2009): CSR for sparse graphs
5. Morgan (1965): Canonical numbering
6. Rappoport (2020): ChemCore benchmarks

**Implementações de Referência**:
- RDKit: `Chem/SmilesParse/`
- ChemCore (Rust): [GitHub - rapodaca/chemcore](https://github.com/rapodaca/chemcore)
- stb libraries: Filosofia single-header

---

**Última atualização**: 8 de dezembro de 2025  
**Próxima revisão**: Após implementação do MVP
