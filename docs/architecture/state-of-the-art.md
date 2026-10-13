# Estado da Arte em Parsing SMILES

> Baseado em revisão sistemática de literatura (SLR) realizada em dezembro de 2025.
> Revisado em outubro de 2026 (v0.1.0): números de desempenho e memória substituídos por medições de [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md); a seção de percepção de anéis descreve a implementação atual.

## Visão Geral

Este documento sintetiza o estado da arte em parsing de notação SMILES, estruturas de dados para grafos moleculares e algoritmos de quimioinformática. O objetivo é informar decisões arquiteturais da libsml.

---

## 1. Toolkits Existentes

### RDKit (C++14/17)

**Arquitetura**:
- Modelo orientado a objetos (classes `Atom`, `Bond`, `Molecule`)
- Dependências: Boost, CMake, Eigen
- Parser: LALR(1) baseado em Bison

**Performance** (medida no mesmo hardware que a libsml, RDKit 2025.09.3, Tox21, 1 thread; [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):
- Throughput: 69.694 mol/s (`sanitize=False`) e 11.775 mol/s (`sanitize=True`)
- Memória: ~23.298 bytes por molécula mantida em memória (100.000 moléculas do ChEMBL, ~29 átomos pesados em média)
- Alocação: um objeto por átomo e por ligação

**Limitações**:
- Não portável para embedded systems
- Complexidade de integração (C++ templates, Boost)
- Taxa de cache miss de 20,41% ao analisar 100.000 moléculas do ChEMBL (`perf stat`), contra 4,32% da libsml

### OpenBabel (C++11)

**Características**:
- Versatilidade excepcional (100+ formatos químicos)
- Arquitetura de plugins
- Dependências: libxml2, CMake

**Medições** (OpenBabel 3.1.0, mesmo hardware; [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):
- Throughput: 31.473 mol/s (`pybel.readstring`, parsing com percepção, Tox21, 1 thread)
- Memória: ~14.063 bytes por molécula (`OBMol`, 100.000 moléculas do ChEMBL)

### ChemCore (Rust)

**Características**:
- Toolkit de quimioinformática em Rust, de R. Apodaca
- Exemplo de toolkit moderno fora do ecossistema C++

**Observação**: não reproduzimos benchmarks do ChemCore; nenhuma comparação de desempenho com ele é citada nesta documentação.

---

## 2. Teoria de Linguagens Formais

### Classificação de SMILES na Hierarquia de Chomsky

```
Hierarquia:
├── Regular (FSA)           Insuficiente (não trata ramificações)
├── Context-Free (PDA)      Adequada (ramificações via pilha)
├── Context-Sensitive        Anéis (tratados semanticamente)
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
| **Adjacency Matrix** | $O(1)$ | $O(V^2)$ | Médio | Alta |  Pobre (grafos esparsos) |
| **Linked Adj. List** | $O(deg)$ | Médio | Baixo | Alta |  Razoável (fácil construir, lento traversar) |
| **CSR (Flat Arrays)** | $O(deg)$ | $O(V+E)$ | Alto | Baixa |  **Excelente** (ideal para grafos parseados) |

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
- Compacto: na libsml, ~1.870 bytes por molécula (~64 bytes por átomo pesado, incluindo o overhead de `malloc` por molécula), medido sobre 100.000 moléculas do ChEMBL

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
- Objetivo: encontrar uma base mínima de ciclos (MCB)
- Problema: a SSSR não é única em sistemas simétricos; por isso a literatura recomenda descritores canônicos como os Relevant Cycles (união de todas as bases mínimas) e as Unique Ring Families (URFs, Kolodzik et al., 2012)

**Número ciclomático (posto do espaço de ciclos)**:
$$R = E - V + C$$
($C$ = número de componentes conexos; para um grafo conexo, $C = 1$)

**Implementação na libsml** (`smiles_detect_rings`):
1. Verifica se o grafo é simples e trata o caso acíclico diretamente
2. Separa os sistemas de anéis (componentes biconexos com ciclo, Hopcroft-Tarjan iterativo)
3. Em cada sistema: famílias de ciclos de Vismara com BFS em duas passadas, relevância em GF(2) e a relação de URF de Kolodzik et al. (2012), espelhando o RingDecomposerLib (Flachsenberg, Andresen e Rarey, 2017)
4. SSSR: base mínima gulosa sobre os protótipos relevantes em ordem canônica (ranks de Weisfeiler-Lehman, índice do átomo como último desempate)

O resultado é canônico e independente da ordem dos átomos, sem limite de tamanho ou número de anéis, e a decomposição é iterativa. Em 2.854.815 moléculas do ChEMBL 36, a libsml teve 0 divergências em relação ao RingDecomposerLib (número de URFs, ciclos relevantes e conjuntos de átomos e ligações de cada URF).

### Aromaticidade

**Regra de Hückel**:
$$\text{Aromático} \Leftrightarrow \text{ciclo planar com } 4n + 2 \text{ elétrons } \pi$$

Na libsml, a regra é avaliada nos ciclos relevantes de tamanho 3 a 8 de cada URF, exigindo átomos com hibridização sp2 (um carbono precisa de ligação dupla com um vizinho do ciclo). A concordância de átomos aromáticos com o RDKit no ChEMBL 36 é de 99,84%.

**Tabela de Contribuições** (exemplos):
| Átomo | SMILES | Elétrons $\pi$ |
|-------|--------|----------------|
| Carbono sp² | `c` | 1 |
| Nitrogênio pirrol | `[nH]` | 2 |
| Nitrogênio piridina | `n` | 1 |
| Oxigênio furano | `o` | 2 |

**Kekulização**:
- Problema: Perfect Matching em grafo
- Solução na literatura: Backtracking (mais simples que Blossom para moléculas)
- Na libsml: não implementada como etapa separada; a contagem de elétrons π usa as ligações escritas no SMILES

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

**Complexidade**: $O(k \cdot (V + E) + V \log V)$ para $k$ iterações de refinamento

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

**Na libsml**:
- Grafo simples com flag de aromaticidade por átomo e tipo de ligação aromático
- Hipergrafos e reações químicas não fazem parte do [`ROADMAP.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/ROADMAP.md)

---

## 6. Benchmarks e Métricas

### Resultados medidos

As metas originais desta revisão foram substituídas pelos valores medidos em um AMD Ryzen 5 5500U (RDKit 2025.09.3, OpenBabel 3.1.0; [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)). Throughput em Tox21 (7.831 moléculas), 1 thread; memória com 100.000 moléculas do ChEMBL mantidas em memória.

| Métrica | RDKit | OpenBabel | **libsml** |
|---------|-------|-----------|------------|
| Throughput, parsing sintático | 69.694 mol/s (`sanitize=False`) | — | **1.350.000 mol/s** (~19×) |
| Throughput, pipeline completo † | 11.775 mol/s (`sanitize=True`) | 31.473 mol/s (`readstring`) | **700.000 mol/s** (~59× / ~22×) |
| Memória por molécula | ~23.298 bytes | ~14.063 bytes | **~1.870 bytes** |
| Taxa de cache miss (100k ChEMBL) | 20,41% | — | **4,32%** |
| Dependências | Boost, Eigen | — | **Zero** |

† Provisório: medido com a percepção de anéis anterior, que não calculava uma SSSR verdadeira. Será medido novamente após a correção da percepção de anéis.

A estimativa manual anterior para o benzeno (76 bytes, "~15× menor") foi descartada em favor da medição de pico de RSS acima, sobre uma amostra heterogênea.

---

## 7. Gaps Identificados

### O Que Falta no Ecossistema

Lacunas apontadas pela revisão de dezembro de 2025 (entre os toolkits analisados):

1. **Biblioteca C Pura**: nenhum dos toolkits analisados oferece um parser SMILES completo em C99
2. **Zero Dependências**: os toolkits analisados dependem de frameworks ou bibliotecas externas
3. **Single-Header**: a filosofia stb não aparece nos toolkits analisados
4. **Embedded-Ready**: nenhum dos toolkits analisados visa microcontroladores
5. **FFI-Friendly**: bindings para Rust/Zig são dificultados por templates C++

### Oportunidades

**Casos de uso potenciais** (hipóteses; a libsml não foi validada nesses ambientes):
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
- Implementado como laço iterativo sobre os tokens com pilha explícita de ramificações

#### Data Structure
**Escolha**: CSR + SoA hybrid
- Parsing: Dynamic arrays (como C++ vector, mas em C)
- Runtime: Freeze para CSR imutável
- Hot/Cold: Separar topologia de propriedades

#### Memory Management
**Escolha**: Arena Allocation
- Implementado: `SmilesArena` (`smiles_arena_init`, `smiles_parse_into`), com reset em $O(1)$
- Fora do modo arena, os arrays de cada grafo ocupam um único bloco contíguo
- Não implementado: modo `no-malloc` com buffers fornecidos pelo usuário

#### Tokenizer
**Escolha**: Hand-written DFA
- Zero-copy: Retornar enums, não strings
- Implementado manualmente em C (sem geração de código)

#### Algorithms (MVP)
Estado na v0.1.0:

1. **Ring Perception**: base mínima de ciclos (SSSR), Relevant Cycles e Unique Ring Families (ver seção 4)
2. **Aromaticity**: regra de Hückel nos ciclos relevantes de tamanho 3 a 8, com pré-condição sp2
3. **Canonicalization**: algoritmo de Morgan (experimental, `smiles_algorithms.h`)
4. **Validation**: valência (padrão) e número ciclomático $R = E - V + C$

---

## 9. Referências Críticas

**Leitura Obrigatória**:

1. Weininger (1988): SMILES original paper
2. OpenSMILES (2016): Especificação formal
3. Berger et al. (2004): Counterexamples in chemical ring perception (*J. Chem. Inf. Comput. Sci.*, 44(2), 323-331)
4. Buluç et al. (2009): CSR for sparse graphs
5. Morgan (1965): Canonical numbering
6. Vismara (1997): Union of all the minimum cycle bases of a graph (*Electronic Journal of Combinatorics*, 4, R9)
7. Kolodzik, Urbaczek e Rarey (2012): Unique Ring Families (*Journal of Chemical Information and Modeling*, 52(8), 2013-2021)
8. Flachsenberg, Andresen e Rarey (2017): RingDecomposerLib (*Journal of Chemical Information and Modeling*, 57(2), 122-126)

**Implementações de Referência**:
- RDKit: `Chem/SmilesParse/`
- ChemCore (Rust): [GitHub - rapodaca/chemcore](https://github.com/rapodaca/chemcore)
- RingDecomposerLib: oráculo usado na validação da percepção de anéis (ver `NOTICE`)
- stb libraries: Filosofia single-header

---

**Revisão da literatura**: 8 de dezembro de 2025  
**Última atualização**: 13 de outubro de 2026 (v0.1.0)
