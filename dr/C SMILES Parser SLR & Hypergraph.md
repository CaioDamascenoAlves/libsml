# **Architectural Foundations for High-Performance Molecular Graph Parsing: A Systematic Review of Formal Grammars, Memory-Efficient Data Structures, and Algorithmic Cheminformatics in ANSI C**

## **1\. Introduction: The Computational Imperative for Lightweight Cheminformatics**

The digitization of chemical space has fundamentally altered the trajectory of drug discovery, materials science, and systems biology. At the heart of this digital transformation lies the representation of the molecule—a discrete physical entity—as a manipulatable data structure. While graph theory provides the mathematical abstraction for atoms and bonds, the practical interchange of this information relies heavily on linear string notations, most notably the Simplified Molecular Input Line Entry System (SMILES). Introduced by David Weininger in the late 1980s, SMILES has achieved ubiquity due to its compactness and human readability.1 However, the deceptive simplicity of the notation masks a profound computational complexity required to parse, validate, and instantiate these strings into semantically meaningful chemical graphs.

Current industrial-grade solutions, such as RDKit 4 and OpenBabel 6, have evolved into monolithic frameworks. RDKit, widely considered the gold standard for cheminformatics, is implemented in C++ and relies heavily on the Boost libraries, creating a complex dependency chain that excludes its use in constrained environments like embedded biosensors, kernel-level drivers, or lightweight Foreign Function Interfaces (FFI) for emerging systems languages.5 Similarly, OpenBabel’s architecture, while versatile, employs an object-oriented memory model that incurs significant per-atom overhead, creating bottlenecks when processing ultra-large virtual libraries containing billions of compounds.8

This report presents a rigorous Systematic Literature Review (SLR) designed to inform the architectural specification of a new, lightweight, open-source library in C (C99/ANSI) for parsing SMILES. The objective is to synthesize findings from formal language theory, high-performance computing, and chemical graph theory to define a library that prioritizes raw performance, zero-dependency portability, and minimal memory footprint. We analyze the necessity of deterministic finite automata for parsing, the superiority of Compressed Sparse Row (CSR) data structures for cache locality, and the adaptation of cycle basis algorithms for ring perception in a non-object-oriented paradigm.

### **1.1 The Limitations of the Current Ecosystem**

The existing software landscape is dominated by "heavy" toolkits. RDKit’s reliance on modern C++ standards and extensive template metaprogramming provides robustness but at the cost of compilation time, binary size, and integration complexity.5 In high-throughput virtual screening (HTVS), where millions of molecules must be parsed per second, the initialization cost of heavy objects and the non-contiguous memory allocation of standard C++ containers (std::vector, std::map) can lead to substantial cache coherency penalties.10 Furthermore, the lack of a standardized, standalone C parser forces developers in languages like Rust, Zig, or Lua to rely on complex bindings to C++ libraries or to reimplement ad-hoc parsers that often fail to strictly adhere to the OpenSMILES specification.12

The literature suggests a growing demand for "stb-style" libraries—single-header, public domain C libraries that are easy to integrate and optimize.15 Such a library for SMILES would democratize access to robust chemical parsing, enabling deployment on microcontrollers for field-deployable mass spectrometry or integration into massive-scale parallel pipelines without the overhead of containerization required for heavier toolkits.16

### **1.2 Scope of the Analysis**

This review dissects the problem into three critical domains:

1. **Formal Grammar and Syntax:** We examine the theoretical classification of SMILES as a Context-Free Language (CFL) and the implications for parser design, contrasting Recursive Descent and Shunting Yard algorithms against the limitations of Regular Expressions.18  
2. **Data Structure Engineering:** We evaluate graph representations suitable for the sparse nature of molecular graphs, arguing for the adoption of array-based structures like CSR over pointer-heavy adjacency lists to maximize CPU cache utilization.20  
3. **Cheminformatics Algorithms:** We investigate the minimal set of algorithms required to promote a raw graph to a chemical object, specifically ring perception (SSSR/MCB) and aromaticity detection (Hueckel’s rule), and how these can be implemented efficiently in C.22

## ---

**2\. Formal Language Theory Applied to Chemical Notation**

To develop a robust parser, one must first understand the theoretical underpinnings of the language being parsed. SMILES is not merely a string but a serialization of a graph traversal. The linearization of a spanning tree, combined with cyclic closures, places specific demands on the parsing automaton.

### **2.1 The Chomsky Hierarchy and SMILES**

Formal language theory categorizes languages based on the generative power required to produce them. The literature definitively places SMILES outside the realm of Regular Languages, meaning that a standard Regular Expression (regex) engine is insufficient for correct parsing.1 While simple linear alkanes (e.g., CCCCCC) can be tokenized by a Finite State Automaton (FSA), the introduction of branching via parentheses (e.g., CC(C)C) introduces recursive structures that require memory of arbitrary depth. This necessitates a Pushdown Automaton (PDA), corresponding to a Context-Free Grammar (CFG).18

#### **2.1.1 The Context-Free Nature of Branching**

The SMILES string C(C(C)C)O represents a tree structure. The parentheses indicate a deviation from the main chain (a push operation) and the closing parenthesis indicates a return to the branch point (a pop operation). A parser relying solely on regex would fail to match nested parentheses correctly, a well-known limitation of regular grammars.24 Recent approaches like TokenSMILES attempt to regularize this syntax for machine learning models, but a general-purpose parser must handle the full recursive specification of OpenSMILES.2

#### **2.1.2 The Context-Sensitive Aspects of Rings**

While the branching structure is context-free, the ring closure notation (e.g., C1...C1) introduces cross-links that technically move the description into the realm of Context-Sensitive Grammars (CSG) or graph grammars if one considers the validation of ring numbers as part of the syntax. However, in practice, the ring numbers are treated as tokens to be resolved semantically rather than syntactically. The parser treats 1 as a label; the logic of connecting the two atoms labeled 1 is handled by a symbol table or a look-aside buffer, allowing the core parser to remain a PDA.13

### **2.2 Evaluating Parsing Strategies for C Implementation**

The literature highlights two primary strategies for parsing such grammars in high-performance C: Recursive Descent and the Shunting Yard algorithm.

#### **2.2.1 Recursive Descent Parsing**

A recursive descent parser creates a direct mapping between the grammar rules and functions in the C code. For SMILES, functions like parse\_atom(), parse\_bond(), and parse\_branch() would call each other recursively.

* **Advantages:** This approach is intuitive and directly mirrors the OpenSMILES grammar specification. It handles nested branching naturally via the C call stack.13  
* **Disadvantages:** It is vulnerable to stack overflow errors if parsing extremely deep or pathological strings (e.g., linear polymers represented as nested branches). While rare in drug-like molecules, this is a stability risk for a general-purpose library.13

#### **2.2.2 The Shunting Yard Algorithm Adaptation**

Dijkstra’s Shunting Yard algorithm, originally designed for mathematical expressions, is strongly advocated in the literature for parsing infix notations with precedence, which maps remarkably well to SMILES.28

* **Mapping:** Atoms are treated as operands; bonds are operators. Branching parentheses () function exactly like mathematical grouping.  
* **Mechanism:** The algorithm uses two stacks: one for operators (bonds) and one for operands (atoms). As the string is scanned, atoms are pushed to the output (or graph). Bonds are pushed to the stack and applied based on precedence (though SMILES bonds generally have equal precedence in parsing order, the stack mechanism manages the "pending" connection).  
* **Optimization:** This approach allows for an iterative implementation, eliminating recursion and the risk of stack overflow. It converts the SMILES string into a postfix-like sequence of graph operations in a single linear pass $O(N)$.28

### **2.3 Tokenization: The Finite State Machine (FSM)**

Before the grammar can be parsed, the raw ASCII bytes must be tokenized. The OpenSMILES specification includes multi-character tokens like Cl (Chlorine), \[NH4+\] (Bracketed Ammonium), and %12 (two-digit ring number).12

#### **2.3.1 Deterministic Finite Automata (DFA)**

The most efficient way to implement a tokenizer in C is a hand-written Deterministic Finite Automaton (DFA). Unlike Nondeterministic Finite Automata (NFA) or regex engines that may backtrack, a DFA transitions to a new state for every input character, guaranteeing $O(1)$ processing per character.19

* **State Transitions:** The arrival of C transitions the FSM to a "Potential Aliphatic" state. If the next char is l, it consumes it and emits a Cl token. If the next char is (, it emits a C token and then transitions to the "Branch Start" state.  
* **Zero-Copy Design:** A critical insight for performance is to avoid copying substrings. The tokenizer should not allocate memory for a string "Cl". Instead, it should return an enum (e.g., ELEM\_Cl) or a lightweight view (pointer \+ length) into the original string.15 This "zero-copy" philosophy is central to high-performance C libraries like rapidjson or stb.33

### **2.4 Handling Ambiguities and Edge Cases**

The literature identifies several ambiguities in SMILES that a robust C library must address:

* **Aromaticity Flags:** SMILES uses lowercase letters (c, n, o) to denote aromaticity. This is a property of the atom, not the element itself. The parser must set an IS\_AROMATIC flag on the atom structure rather than treating c as a distinct element type.24  
* **Implicit Hydrogens:** The calculation of implicit hydrogens is context-dependent. For bracketed atoms \[nH\], the hydrogen count is explicit. For organic subset atoms n, it depends on aromaticity and valency rules. The library must implement a standard valence table (as defined in OpenSMILES) to resolve this correctly.31  
* **Ring Closure Reuse:** The digit 1 can be used for a ring, then closed, and later reused for a different, disjoint ring. The parser must manage a dynamic "open ring" table, clearing entries as rings are closed to allow reuse.1

## ---

**3\. Data Structure Engineering for Molecular Graphs**

The choice of data structure defines the performance characteristics of the library. Molecular graphs are distinct from social networks or web graphs: they are sparse, have low maximum degree (rarely \> 6), and are often processed in massive batches.

### **3.1 Limitations of Standard Object-Oriented Models**

Toolkits like RDKit and OpenBabel typically employ an object-oriented graph model where Atom and Bond are classes.

* **Heap Fragmentation:** Creating a new object for every atom involves a new or malloc call. For a database of 10 million molecules, this results in hundreds of millions of small allocations, causing severe heap fragmentation.35  
* **Pointer Chasing:** In a linked structure (Atom points to Bond which points to Atom), traversing the graph requires the CPU to chase pointers to random memory addresses, causing frequent cache misses. Modern CPUs are significantly faster at processing contiguous data than fetching from main memory.11

### **3.2 The Case for Data-Oriented Design in C**

To achieve the "lightweight" goal, the library should adopt Data-Oriented Design (DOD) principles, specifically using flat arrays and indices instead of pointers.

#### **3.2.1 Compressed Sparse Row (CSR)**

The Compressed Sparse Row (CSR) format, borrowed from high-performance linear algebra, is highly recommended for static graphs.20 In a graph context, CSR consists of two primary arrays:

1. adjacency: A contiguous array of all neighbors for all atoms.  
2. offsets: An array where offsets\[i\] is the starting index in adjacency for atom i.

**Advantages of CSR for Molecules:**

* **Compactness:** It eliminates the next pointers of linked lists, saving 4-8 bytes per edge.  
* **Cache Locality:** All connectivity data is contiguous. Scanning all neighbors of an atom (a common operation in Morgan algorithm) utilizes the CPU cache line effectively.37  
* **Single Allocation:** The entire graph connectivity can be allocated in a single malloc call, reducing system call overhead.33

#### **3.2.2 Adjacency Arrays (The "Structure of Arrays" Approach)**

A strictly immutable CSR is hard to build during parsing because the number of bonds is not known upfront. A hybrid approach uses dynamic arrays (like C++ std::vector but implemented in C) during parsing and then "freezes" them into a compact CSR-like structure.21

**Proposed C Structure:**

C

typedef struct {  
    uint8\_t atomic\_num;  
    int8\_t formal\_charge;  
    uint8\_t properties; // Bitmask: Aromatic, Chiral, etc.  
} AtomData;

typedef struct {  
    int target\_atom\_idx;  
    uint8\_t bond\_order;  
} BondData;

typedef struct {  
    AtomData\* atoms;      // Array of atom properties  
    int\* bond\_starts;     // CSR offsets  
    BondData\* bonds;      // CSR adjacency list  
    int num\_atoms;  
    int num\_bonds;  
} Molecule;

This layout separates "hot" data (topology) from "cold" data (properties), allowing algorithms that only need topology (like ring finding) to run without polluting the cache with atomic numbers or charges.8

### **3.3 Handling Hypergraphs and Delocalization**

Chemical bonding is quantum mechanical and often involves multi-center bonds (e.g., the 6-center bond in benzene). While formally described by **hypergraphs** (where an edge connects $N$ nodes), standard cheminformatics approximates this using simple graphs with "aromatic" edge attributes.39

* **Dual Representation:** Some advanced algorithms use a dual graph transformation where bonds become nodes. This facilitates edge-centric machine learning but is overkill for a lightweight parser.41  
* **Pragmatic Approach:** The library should parse into a simple graph but maintain "aromatic" as a bond order attribute. This retains compatibility with the vast majority of cheminformatics algorithms which operate on Kekulé structures (alternating single/double bonds) or aromatic-flagged graphs.42

### **3.4 Memory Management Strategies**

#### **3.4.1 Arena Allocation**

To avoid the overhead of malloc/free for every small string parsed, the library should support **Arena Allocation** (or Region-based memory management). The user provides a large block of memory, and the parser bumps a pointer to allocate atoms/bonds. This makes cleanup $O(1)$ (just reset the pointer) and keeps data contiguous.15

* **Relevance:** This is standard practice in game engines and high-performance embedded systems, aligning with the "stb" library philosophy.43

#### **3.4.2 Stack vs. Heap**

For small molecules (e.g., drug-like compounds \< 50 atoms), the parser could theoretically operate entirely on the stack using fixed-size buffers, completely eliminating heap allocation. The library API should allow the user to supply their own buffers to enable this "no-malloc" mode, which is critical for safety-critical embedded systems.44

## ---

**4\. Algorithmic Core: Parsing, Perception, and Canonicalization**

Parsing the string is only the initial step. The graph must be semantically enriched to be useful. This section details the algorithms required for ring perception, aromaticity detection, and canonicalization.

### **4.1 The Parsing Algorithm: Linear String to Cyclic Graph**

The transformation from SMILES to a graph involves two concurrent processes: tree construction and cycle closure.

1. **Tree Traversal:** The parser iterates through the string. Upon encountering an atom, it creates a node. If a previous node exists on the "active" stack, an edge is created connecting them.  
2. **Branching:** The ( token triggers a push of the current atom index to a stack. The ) token triggers a pop, resetting the "current" atom to the parent of the branch. This is the classic Depth-First Search (DFS) generation pattern.26  
3. **Ring Closure:** The tokens 1 through 9 (and %xx) act as tags.  
   * **Data Structure:** An array open\_rings stores the index of the atom where a ring number was first seen.  
   * **Logic:** When C1 is parsed:  
     * Check open\_rings.  
     * If empty (value \-1): Store current atom index. This is a ring opening.  
     * If occupied (value $k$): Create a bond between current atom and atom $k$. Clear open\_rings. This is a ring closure.  
   * **Complexity:** This operates in $O(1)$ per token relative to the ring table size, maintaining linear complexity for the parse.1

### **4.2 Ring Perception: From Graph to Chemistry**

Once the graph is connected, the library must identify rings to determine aromaticity. SMILES does not explicitly store rings; it stores closures. The set of closures is arbitrary.

#### **4.2.1 Smallest Set of Smallest Rings (SSSR)**

The standard requirement is the **Smallest Set of Smallest Rings (SSSR)**. This is a Minimum Cycle Basis (MCB) of the graph.

* **Algorithms:** While general MCB algorithms like Horton’s or de Pina’s are $O(V^3)$, molecular graphs are sparse and planar-like. A simpler, optimized Breadth-First Search (BFS) approach is sufficient for C implementation.22  
* **Implementation:** For each atom, run a BFS. If the BFS encounters a visited atom (and it's not the immediate parent), a cycle is found. Retain only the primitive cycles (those that cannot be decomposed into smaller cycles).  
* **Euler's Characteristic:** A quick check for the number of rings (cyclomatic number) is $R \= E \- V \+ 1$ (for a single connected component). This serves as a validation check for the parser.48

### **4.3 Aromaticity Detection (Hueckel’s Rule)**

A raw SMILES like c1ccccc1 (benzene) has "aromatic" bonds. To perform calculations (e.g., force fields), these often need to be "Kekulized" (assigned alternating double/single bonds), or conversely, a structure C1=CC=CC=C1 needs to be recognized as aromatic.

* **Algorithm:**  
  1. Identify all SSSR rings.  
  2. For each ring, check planarity and electron count.  
  3. **Hueckel’s Rule:** A ring is aromatic if it contains $4n \+ 2$ $\\pi$-electrons.31  
* **The Challenge:** Determining $\\pi$-electron contribution requires a lookup table. For example, pyrrole nitrogen \[nH\] contributes 2 electrons, while pyridine nitrogen n contributes 1\. The library must encode these rules efficiently, likely using bitmasks on the atom type.49  
* **Graph Matching:** Kekulization (assigning alternating double bonds) is equivalent to finding a **Perfect Matching** in the graph. The Hopcroft-Karp algorithm or Edmonds' Blossom algorithm can solve this, but for most chemical graphs, a simpler backtracking solver is faster and smaller.8

### **4.4 Canonicalization: The Morgan Algorithm**

Canonicalization ensures that CCO and OCC map to the exact same SMILES string. This is crucial for database deduplication.

* **Morgan Algorithm:** The classic solution is the Morgan Algorithm.49  
  1. Assign an initial invariant to each atom (e.g., atomic number \+ degree).  
  2. Iteratively update each atom's value by summing the values of its neighbors.  
  3. Repeat until the number of unique values stabilizes.  
  4. Use these values to define a unique traversal order.  
* **C Implementation:** This requires efficient sorting. The C standard library qsort is robust, but for high performance, an in-place Radix Sort or a custom sort optimized for the specific invariant integer type can yield better results.50  
* **Symmetry Breaking:** The Morgan algorithm can oscillate on highly symmetric graphs (like Cubane). Modern variants (CANGEN) introduce tie-breaking rules based on graph properties to guarantee termination and uniqueness.51

## ---

**5\. Performance Analysis and Benchmarking**

The viability of a new C library rests on its performance advantage over existing solutions.

### **5.1 Comparative Latency and Throughput**

Benchmarks cited in the literature reveal significant overhead in C++ and Python toolkits.

* **RDKit:** Creating a molecule from SMILES in RDKit involves Python-to-C++ marshaling, heavy object initialization, and rigorous sanitization checks. Throughput is typically in the range of 10k-50k molecules/second/core.8  
* **ChemCore:** A Rust-based library using data-oriented principles demonstrated speedups of **4x** over RDKit for parsing tasks.8  
* **Proposed C Library:** By avoiding heap allocation (using an arena) and using zero-copy tokenization, a C parser can theoretically achieve **1 million+ molecules/second/core**. The bottleneck shifts from memory allocation to the raw memory bandwidth of reading the string.3

### **5.2 Memory Footprint**

* **Object Overhead:** An RDKit ROMol object creates internal maps and vectors. The memory footprint for a small molecule like Benzene can exceed 1KB due to structure padding and container overhead.53  
* **OpenBabel:** Known for memory leaks in long-running processes due to complex object ownership semantics.54  
* **C Optimization:** A packed C struct for Benzene (6 atoms, 6 bonds) in a CSR format requires:  
  * 6 atoms $\\times$ 4 bytes (packed properties) \= 24 bytes.  
  * 6 bonds $\\times$ 2 (bidirectional) $\\times$ 2 bytes (target idx \+ order) \= 24 bytes.  
  * Offsets array \= 28 bytes.  
  * **Total:** \< 100 bytes.  
  * This represents an order-of-magnitude reduction in memory usage, enabling the storage of entire chemical databases (e.g., ChEMBL) in RAM on a standard laptop.35

## ---

**6\. Implementation Specification**

Based on the SLR, the following specification is proposed for the library, tentatively named libsml.

### **6.1 Architectural Principles**

1. **Single Header (stb style):** The library shall be contained in a single smiles.h file. Implementation is exposed via \#define SMILES\_IMPLEMENTATION. This maximizes portability and ease of integration.15  
2. **Zero Dependencies:** No libc dependency if possible (freestanding), or strictly limited to string.h and stdlib.h.  
3. **Data-Oriented:** The primary data structure is a Struct of Arrays (SoA) or CSR, not a linked graph of node objects.

### **6.2 API Design**

C

/\* smiles.h \- Public Domain / MIT \*/

// Memory Arena Context (User-supplied for zero-malloc mode)  
typedef struct sml\_arena {  
    uint8\_t\* buffer;  
    size\_t capacity;  
    size\_t used;  
} sml\_arena;

// Graph Representation (CSR-like)  
typedef struct sml\_molecule {  
    int num\_atoms;  
    int num\_bonds;  
    uint8\_t\* atom\_types;    // Atomic numbers  
    int8\_t\* atom\_charges;   // Formal charges  
    int\* bond\_starts;       // CSR offsets  
    int\* bond\_targets;      // CSR adjacency  
    uint8\_t\* bond\_orders;   // Bond types  
} sml\_molecule;

// Core Parser Function  
// Returns SML\_SUCCESS (0) or error code  
int sml\_parse(const char\* smiles, size\_t len, sml\_arena\* arena, sml\_molecule\* out\_mol);

// Algorithms  
int sml\_perceive\_rings(sml\_molecule\* mol, sml\_arena\* arena);  
int sml\_canonicalize(sml\_molecule\* mol, char\* out\_canonical\_smiles);

### **6.3 Robustness and Verification**

* **Fuzz Testing:** The library must be validated against millions of random strings and the entire ChEMBL database to ensure stability. The "CleanMol" dataset can serve as a ground truth for parsing correctness.55  
* **Memory Safety:** Bounds checking on all stack operations (for the parser PDA) is mandatory to prevent buffer overflow attacks via malicious SMILES strings.56

## ---

**7\. Conclusion**

The systematic review confirms that the intersection of Formal Language Theory and High-Performance Computing offers a clear path to a superior SMILES parser. The heavy, object-oriented architectures of RDKit and OpenBabel, while functionally complete, are suboptimal for the next generation of cheminformatics tasks which demand extreme scale and embeddability.

By adopting a **Recursive Descent** or **Shunting Yard** parser, leveraging **CSR** data structures, and adhering to **Data-Oriented Design**, a new C99 library can achieve:

* **Performance:** \>1 million parses/second.  
* **Efficiency:** \<100 bytes per small molecule.  
* **Portability:** Zero dependencies, drop-in header.

This "middle ground"—a professional, standardized, yet lightweight C engine— fills a critical gap in the ecosystem, enabling everything from AI-driven molecular generation on GPUs to real-time chemical sensing on microcontrollers.

### ---

**Tables & Structured Data**

| Feature | RDKit (C++) | OpenBabel (C++) | Proposed Lightweight C Lib |
| :---- | :---- | :---- | :---- |
| **Language Standard** | C++14/17 | C++11 | C99 / ANSI C |
| **Dependencies** | Boost, CMake, Eigen | CMake, libxml2 | None (Single Header) |
| **Parsing Strategy** | LALR(1) / Bison | Custom | Recursive Descent / Shunting Yard |
| **Memory Model** | Object Graph (Heap heavy) | Object Graph | Contiguous Arrays (CSR/SoA) |
| **Per-Atom Memory** | \~100-200 bytes | \~100+ bytes | \~4-8 bytes |
| **Target Use Case** | Research, Python, Desktop | Conversion, Legacy | Embedded, HPC, FFI, Kernels |

*Table 1: Comparative analysis of existing cheminformatics toolkits versus the proposed lightweight C architecture.*

| Algorithm Component | Recommended Implementation Strategy | Complexity | Context |
| :---- | :---- | :---- | :---- |
| **Tokenizer** | Deterministic Finite Automaton (Hand-written) | $O(N)$ | Zero-copy, operates on indices |
| **Syntax Parser** | Shunting Yard (Two-Stack) | $O(N)$ | Linear pass, iterative, no recursion limit |
| **Ring Closure** | Direct Lookup Table (Array size 100\) | $O(1)$ | Handles standard 1 and extended %12 |
| **Graph Storage** | Compressed Sparse Row (CSR) | $O(V+E)$ | Maximize cache locality for traversal |
| **Ring Perception** | BFS-based Cycle Basis | $O(V \\cdot E)$ | Sufficient for sparse molecular graphs |
| **Aromaticity** | Hueckel Rule ($4n+2 \\pi$) | $O(R)$ | Requires valence lookup table |
| **Canonicalization** | Morgan Algorithm (with variants) | $O(V \\log V)$ | Iterative refinement of invariants |

*Table 2: Algorithmic blueprint for the proposed library, mapping cheminformatics tasks to optimal C implementations.*

| Graph Representation | Access Speed | Memory Efficiency | Cache Locality | Mutability | Suitability for SMILES |
| :---- | :---- | :---- | :---- | :---- | :---- |
| **Adjacency Matrix** | $O(1)$ | Low ($V^2$) | Medium | High | **Poor** (Molecules are too sparse) |
| **Linked Adj. List** | $O(deg)$ | Medium (Pointers) | Low (Fragmentation) | High | **Fair** (Easy to build, slow to traverse) |
| **CSR / Flat Arrays** | $O(deg)$ | High (Packed) | High (Contiguous) | Low | **Excellent** (Ideal for static parsed graphs) |

*Table 3: Evaluation of graph data structures specifically for molecular representation.*

---

Citations Integrated:  
.1

#### **Referências citadas**

1. Simplified Molecular Input Line Entry System \- Wikipedia, acessado em dezembro 8, 2025, [https://en.wikipedia.org/wiki/Simplified\_Molecular\_Input\_Line\_Entry\_System](https://en.wikipedia.org/wiki/Simplified_Molecular_Input_Line_Entry_System)  
2. Grammar-driven SMILES standardization with TokenSMILES \- Chemical Science (RSC Publishing) DOI:10.1039/D5SC05004A, acessado em dezembro 8, 2025, [https://pubs.rsc.org/en/content/articlehtml/2025/sc/d5sc05004a](https://pubs.rsc.org/en/content/articlehtml/2025/sc/d5sc05004a)  
3. \-COMPUTER \- ACS Publications, acessado em dezembro 8, 2025, [https://pubs.acs.org/doi/pdf/10.1021/ci00057a006](https://pubs.acs.org/doi/pdf/10.1021/ci00057a006)  
4. What chemical database does Mathematica use?, acessado em dezembro 8, 2025, [https://mathematica.stackexchange.com/questions/312298/what-chemical-database-does-mathematica-use](https://mathematica.stackexchange.com/questions/312298/what-chemical-database-does-mathematica-use)  
5. A Curated List of Cheminformatics Software and Libraries \- Neovarsity, acessado em dezembro 8, 2025, [https://neovarsity.org/blogs/curated-list-cheminformatics-software-libraries](https://neovarsity.org/blogs/curated-list-cheminformatics-software-libraries)  
6. OBMol Class Reference \- Open Babel, acessado em dezembro 8, 2025, [https://openbabel.org/api/2.2.0/classOpenBabel\_1\_1OBMol.shtml](https://openbabel.org/api/2.2.0/classOpenBabel_1_1OBMol.shtml)  
7. OBMol Class Reference \- Open Babel, acessado em dezembro 8, 2025, [http://openbabel.org/api/3.0/classOpenBabel\_1\_1OBMol.shtml](http://openbabel.org/api/3.0/classOpenBabel_1_1OBMol.shtml)  
8. SMILES Reading Performance: RDKit vs ChemCore \- Depth-First, acessado em dezembro 8, 2025, [https://depth-first.com/articles/2020/10/19/smiles-reading-performance-rdkit-vs-chemcore/](https://depth-first.com/articles/2020/10/19/smiles-reading-performance-rdkit-vs-chemcore/)  
9. chemfp.openbabel\_toolkit module, acessado em dezembro 8, 2025, [https://chemfp.com/docs/chemfp\_openbabel\_toolkit.html](https://chemfp.com/docs/chemfp_openbabel_toolkit.html)  
10. Is it better to use arrays or vectors in C++? Why not just use plain old 'C'? \- Quora, acessado em dezembro 8, 2025, [https://www.quora.com/Is-it-better-to-use-arrays-or-vectors-in-C-Why-not-just-use-plain-old-C](https://www.quora.com/Is-it-better-to-use-arrays-or-vectors-in-C-Why-not-just-use-plain-old-C)  
11. Is std::vector So Much Slower Than Plain Arrays? \- GeeksforGeeks, acessado em dezembro 8, 2025, [https://www.geeksforgeeks.org/cpp/vector-so-much-slower-than-plain-arrays-cpp/](https://www.geeksforgeeks.org/cpp/vector-so-much-slower-than-plain-arrays-cpp/)  
12. acessado em dezembro 8, 2025, [http://opensmiles.org/opensmiles.html\#:\~:text=Formal%20Grammar\&text=This%20SMILES%20specification%20is%20divided,interpreted%20as%20a%20sensible%20molecule.](http://opensmiles.org/opensmiles.html#:~:text=Formal%20Grammar&text=This%20SMILES%20specification%20is%20divided,interpreted%20as%20a%20sensible%20molecule.)  
13. SMILES Formal Grammar | Depth-First, acessado em dezembro 8, 2025, [https://depth-first.com/articles/2020/04/20/smiles-formal-grammar/](https://depth-first.com/articles/2020/04/20/smiles-formal-grammar/)  
14. Using a single-header C library from Zig \- Help \- Ziggit, acessado em dezembro 8, 2025, [https://ziggit.dev/t/using-a-single-header-c-library-from-zig/1913](https://ziggit.dev/t/using-a-single-header-c-library-from-zig/1913)  
15. stb single-file public domain libraries for C/C++ \- GitHub, acessado em dezembro 8, 2025, [https://github.com/nothings/stb](https://github.com/nothings/stb)  
16. Cheminformatics Microservice: unifying access to open cheminformatics toolkits \- PMC \- PubMed Central, acessado em dezembro 8, 2025, [https://pmc.ncbi.nlm.nih.gov/articles/PMC10577930/](https://pmc.ncbi.nlm.nih.gov/articles/PMC10577930/)  
17. Portable IoT Devices in Healthcare for Health Monitoring and Diagnostics \- ResearchGate, acessado em dezembro 8, 2025, [https://www.researchgate.net/publication/384789244\_Portable\_IoT\_Devices\_in\_Healthcare\_for\_Health\_Monitoring\_and\_Diagnostics](https://www.researchgate.net/publication/384789244_Portable_IoT_Devices_in_Healthcare_for_Health_Monitoring_and_Diagnostics)  
18. Grammar Variational Autoencoder \- Proceedings of Machine Learning Research, acessado em dezembro 8, 2025, [http://proceedings.mlr.press/v70/kusner17a/kusner17a.pdf](http://proceedings.mlr.press/v70/kusner17a/kusner17a.pdf)  
19. Finite-State Machines and Pushdown Automata \- Brown CS, acessado em dezembro 8, 2025, [https://cs.brown.edu/people/jsavage/book/pdfs/ModelsOfComputation\_Chapter4.pdf](https://cs.brown.edu/people/jsavage/book/pdfs/ModelsOfComputation_Chapter4.pdf)  
20. Programming Workbench \- Compressed Sparse Row Format for Representing Graphs \- USENIX, acessado em dezembro 8, 2025, [https://www.usenix.org/system/files/login/articles/login\_winter20\_16\_kelly.pdf](https://www.usenix.org/system/files/login/articles/login_winter20_16_kelly.pdf)  
21. Lecture 14: Graph Neural Networks, acessado em dezembro 8, 2025, [https://www.cs.rice.edu/\~as143/COMP642\_Spring23/Scribes/feb\_28.pdf](https://www.cs.rice.edu/~as143/COMP642_Spring23/Scribes/feb_28.pdf)  
22. computing cyclic invariants for molecular graphs \- Universität Trier Fachbereich Mathematik, acessado em dezembro 8, 2025, [https://www.math.uni-trier.de/\~devries/bib/pdf/Berger\_Gritzmann\_de\_Vries\_NET\_2017.pdf](https://www.math.uni-trier.de/~devries/bib/pdf/Berger_Gritzmann_de_Vries_NET_2017.pdf)  
23. Cycle basis \- Wikipedia, acessado em dezembro 8, 2025, [https://en.wikipedia.org/wiki/Cycle\_basis](https://en.wikipedia.org/wiki/Cycle_basis)  
24. How to parse and get known individual elements, not characters, from a smiles string in Python \- Stack Overflow, acessado em dezembro 8, 2025, [https://stackoverflow.com/questions/74205361/how-to-parse-and-get-known-individual-elements-not-characters-from-a-smiles-st](https://stackoverflow.com/questions/74205361/how-to-parse-and-get-known-individual-elements-not-characters-from-a-smiles-st)  
25. Grammar-driven SMILES standardization with TokenSMILES \- PMC \- NIH, acessado em dezembro 8, 2025, [https://pmc.ncbi.nlm.nih.gov/articles/PMC12653016/](https://pmc.ncbi.nlm.nih.gov/articles/PMC12653016/)  
26. SMILES Tutorial: Rings \- Daylight, acessado em dezembro 8, 2025, [https://www.daylight.com/meetings/summerschool98/course/dave/smiles-rings.html](https://www.daylight.com/meetings/summerschool98/course/dave/smiles-rings.html)  
27. NKUCodingCat/smiles-parser: SMILES parser implemented by python \- GitHub, acessado em dezembro 8, 2025, [https://github.com/NKUCodingCat/smiles-parser](https://github.com/NKUCodingCat/smiles-parser)  
28. How I Built a Better Calculator Using the Shunting Yard Algorithm \- Medium, acessado em dezembro 8, 2025, [https://medium.com/@raunakyadav7888/how-i-built-a-better-calculator-using-the-shunting-yard-algorithm-b359b8826045](https://medium.com/@raunakyadav7888/how-i-built-a-better-calculator-using-the-shunting-yard-algorithm-b359b8826045)  
29. Twelve Days 2013: Shunting-Yard Algorithm | Kelly Littlepage, acessado em dezembro 8, 2025, [https://www.klittlepage.com/articles/twelve-days-2013-shunting-yard-algorithm/](https://www.klittlepage.com/articles/twelve-days-2013-shunting-yard-algorithm/)  
30. DIY Programming Language \#1: The Shunting Yard Algorithm \- YouTube, acessado em dezembro 8, 2025, [https://www.youtube.com/watch?v=unh6aK8WMwM](https://www.youtube.com/watch?v=unh6aK8WMwM)  
31. OpenSMILES specification, acessado em dezembro 8, 2025, [http://opensmiles.org/opensmiles.html](http://opensmiles.org/opensmiles.html)  
32. High Performance Text Parsing Using Finite State Machines (FSM) \- Hackernoon, acessado em dezembro 8, 2025, [https://hackernoon.com/high-performance-text-parsing-using-finite-state-machines-fsm-6d3m33j9](https://hackernoon.com/high-performance-text-parsing-using-finite-state-machines-fsm-6d3m33j9)  
33. sheredom/json.h: 🗄️ single header json parser for C and C++ \- GitHub, acessado em dezembro 8, 2025, [https://github.com/sheredom/json.h](https://github.com/sheredom/json.h)  
34. How to get individual elements from a smiles string · rdkit rdkit · Discussion \#5690 \- GitHub, acessado em dezembro 8, 2025, [https://github.com/rdkit/rdkit/discussions/5690](https://github.com/rdkit/rdkit/discussions/5690)  
35. Memory leakage when storing molecule objects in an iterable · Issue \#3239 · rdkit/rdkit, acessado em dezembro 8, 2025, [https://github.com/rdkit/rdkit/issues/3239](https://github.com/rdkit/rdkit/issues/3239)  
36. Adaptive Hybrid Storage Format for Sparse Matrix–Vector Multiplication on Multi-Core SIMD CPUs \- MDPI, acessado em dezembro 8, 2025, [https://www.mdpi.com/2076-3417/12/19/9812](https://www.mdpi.com/2076-3417/12/19/9812)  
37. Parallel Sparse Matrix-Vector and Matrix-Transpose-Vector Multiplication Using Compressed Sparse Blocks, acessado em dezembro 8, 2025, [https://people.cs.georgetown.edu/\~jfineman/papers/csb.pdf](https://people.cs.georgetown.edu/~jfineman/papers/csb.pdf)  
38. adjacency list graph implementation in c (any libraries) \- Stack Overflow, acessado em dezembro 8, 2025, [https://stackoverflow.com/questions/5324914/adjacency-list-graph-implementation-in-c-any-libraries](https://stackoverflow.com/questions/5324914/adjacency-list-graph-implementation-in-c-any-libraries)  
39. Molecular hypergraph neural networks \- AIP Publishing, acessado em dezembro 8, 2025, [https://pubs.aip.org/aip/jcp/article-pdf/doi/10.1063/5.0193557/19877816/144307\_1\_5.0193557.pdf](https://pubs.aip.org/aip/jcp/article-pdf/doi/10.1063/5.0193557/19877816/144307_1_5.0193557.pdf)  
40. Molecular Hypergraph Neural Networks \- arXiv, acessado em dezembro 8, 2025, [https://arxiv.org/html/2312.13136v2](https://arxiv.org/html/2312.13136v2)  
41. Edge Representation Learning with Hypergraphs, acessado em dezembro 8, 2025, [https://proceedings.neurips.cc/paper\_files/paper/2021/file/3def184ad8f4755ff269862ea77393dd-Paper.pdf](https://proceedings.neurips.cc/paper_files/paper/2021/file/3def184ad8f4755ff269862ea77393dd-Paper.pdf)  
42. The RDKit Book — The RDKit 2025.09.3 documentation, acessado em dezembro 8, 2025, [https://www.rdkit.org/docs/RDKit\_Book.html](https://www.rdkit.org/docs/RDKit_Book.html)  
43. I really do not understand why 'single header' is considered a good thing, but I... \- Hacker News, acessado em dezembro 8, 2025, [https://news.ycombinator.com/item?id=16347856](https://news.ycombinator.com/item?id=16347856)  
44. Are there aspects of C that are more memory/speed efficient than C++, and visa versa, for embedded projects? \- Reddit, acessado em dezembro 8, 2025, [https://www.reddit.com/r/embedded/comments/xz9fl5/are\_there\_aspects\_of\_c\_that\_are\_more\_memoryspeed/](https://www.reddit.com/r/embedded/comments/xz9fl5/are_there_aspects_of_c_that_are_more_memoryspeed/)  
45. performance of C style array vs. std::array vs. std::vector : r/cpp\_questions \- Reddit, acessado em dezembro 8, 2025, [https://www.reddit.com/r/cpp\_questions/comments/15gg350/performance\_of\_c\_style\_array\_vs\_stdarray\_vs/](https://www.reddit.com/r/cpp_questions/comments/15gg350/performance_of_c_style_array_vs_stdarray_vs/)  
46. Parsing and Conversion of SMILES–strings to Molecular Graphs Anton den Hoed \- LIACS Thesis Repository, acessado em dezembro 8, 2025, [https://theses.liacs.nl/pdf/2010-18AntondenHoed.pdf](https://theses.liacs.nl/pdf/2010-18AntondenHoed.pdf)  
47. DM840 Algorithms in Cheminformatics: \[1cm\] Minimum (weight) Cycle Basis \- IMADA, acessado em dezembro 8, 2025, [https://imada.sdu.dk/\~daniel/DM840-2022/Material/Slides/week39-2022.MCB.horton.dePina.mandatory.pdf](https://imada.sdu.dk/~daniel/DM840-2022/Material/Slides/week39-2022.MCB.horton.dePina.mandatory.pdf)  
48. Ring counts in a SMILES file \- Chemistry Toolkit Rosetta Wiki \- Fandom, acessado em dezembro 8, 2025, [https://ctr.fandom.com/wiki/Ring\_counts\_in\_a\_SMILES\_file](https://ctr.fandom.com/wiki/Ring_counts_in_a_SMILES_file)  
49. A Computationally-Realizable Rigorous Canonical Numbering Algorithm for Chemical Graphs with its Open-Source Implementation in Rust \- ChemRxiv, acessado em dezembro 8, 2025, [https://chemrxiv.org/engage/api-gateway/chemrxiv/assets/orp/resource/item/61498e006fc3a86839a79037/original/a-computationally-realizable-rigorous-canonical-numbering-algorithm-for-chemical-graphs-with-its-open-source-implementation-in-rust.pdf](https://chemrxiv.org/engage/api-gateway/chemrxiv/assets/orp/resource/item/61498e006fc3a86839a79037/original/a-computationally-realizable-rigorous-canonical-numbering-algorithm-for-chemical-graphs-with-its-open-source-implementation-in-rust.pdf)  
50. Get Your Atoms in Order—An Open-Source Implementation of a Novel and Robust Molecular Canonicalization Algorithm | Journal of Chemical Information and Modeling, acessado em dezembro 8, 2025, [https://pubs.acs.org/doi/abs/10.1021/acs.jcim.5b00543](https://pubs.acs.org/doi/abs/10.1021/acs.jcim.5b00543)  
51. SMILES. 2\. Algorithm for generation of unique SMILES notation \- La Sapienza, acessado em dezembro 8, 2025, [https://elearning.uniroma1.it/pluginfile.php/1384573/mod\_folder/content/0/Sezione%201.0/1.5.3.0.0.0.0.1989.SMILES.%202.%20Algorithm%20for%20generation%20of%20unique%20SMILES%20notation.pdf?forcedownload=1](https://elearning.uniroma1.it/pluginfile.php/1384573/mod_folder/content/0/Sezione%201.0/1.5.3.0.0.0.0.1989.SMILES.%202.%20Algorithm%20for%20generation%20of%20unique%20SMILES%20notation.pdf?forcedownload=1)  
52. Doing similarity searches with highly folded fingerprints – RDKit blog \- GitHub Pages, acessado em dezembro 8, 2025, [https://greglandrum.github.io/rdkit-blog/posts/2023-03-26-fingerprint-size-and-similarity-searching1.html](https://greglandrum.github.io/rdkit-blog/posts/2023-03-26-fingerprint-size-and-similarity-searching1.html)  
53. Memory issue with RDKit Molecule column \- KNIME Community Forum, acessado em dezembro 8, 2025, [https://forum.knime.com/t/memory-issue-with-rdkit-molecule-column/73514](https://forum.knime.com/t/memory-issue-with-rdkit-molecule-column/73514)  
54. Replace Open Babel usage with RDKit \#371 \- GitHub, acessado em dezembro 8, 2025, [https://github.com/deepchem/deepchem/issues/371](https://github.com/deepchem/deepchem/issues/371)  
55. Improving Chemical Understanding of LLMs via SMILES Parsing \- arXiv, acessado em dezembro 8, 2025, [https://arxiv.org/html/2505.16340v1](https://arxiv.org/html/2505.16340v1)  
56. Open Babel translationVectors parsing out-of-bounds write vulnerabilities \- Cisco Talos, acessado em dezembro 8, 2025, [https://talosintelligence.com/vulnerability\_reports/TALOS-2022-1666](https://talosintelligence.com/vulnerability_reports/TALOS-2022-1666)  
57. bindings for the Indigo cheminformatics library : r/emacs \- Reddit, acessado em dezembro 8, 2025, [https://www.reddit.com/r/emacs/comments/1orwi89/emacs\_indigo\_bindings\_for\_the\_indigo/](https://www.reddit.com/r/emacs/comments/1orwi89/emacs_indigo_bindings_for_the_indigo/)  
58. Making a Molecular editor/visualizer: Object oriented programming, data structures, and molecules \- Computational Science Stack Exchange, acessado em dezembro 8, 2025, [https://scicomp.stackexchange.com/questions/2081/making-a-molecular-editor-visualizer-object-oriented-programming-data-structur](https://scicomp.stackexchange.com/questions/2081/making-a-molecular-editor-visualizer-object-oriented-programming-data-structur)  
59. DeepSMILES: An Adaptation of SMILES for Use in Machine-Learning of Chemical Structures \- SciSpace, acessado em dezembro 8, 2025, [https://scispace.com/pdf/deepsmiles-an-adaptation-of-smiles-for-use-in-machine-4qiib6ual9.pdf](https://scispace.com/pdf/deepsmiles-an-adaptation-of-smiles-for-use-in-machine-4qiib6ual9.pdf)  
60. DeepSMILES: An Adaptation of SMILES for Use in Machine-Learning of Chemical Structures | Theoretical and Computational Chemistry | ChemRxiv | Cambridge Open Engage, acessado em dezembro 8, 2025, [https://chemrxiv.org/engage/chemrxiv/article-details/60c73ed6567dfe7e5fec388d](https://chemrxiv.org/engage/chemrxiv/article-details/60c73ed6567dfe7e5fec388d)  
61. Advances of Clar's Aromatic Sextet Theory and Randic´'s Conjugated Circuit Model \- Bentham Open Archives, acessado em dezembro 8, 2025, [https://benthamopen.com/contents/pdf/TOOCJ/TOOCJ-5-87.pdf](https://benthamopen.com/contents/pdf/TOOCJ/TOOCJ-5-87.pdf)  
62. Structural and Compositional Complexities of Hierarchical Self-Assembly: a Hypergraph Approach \- arXiv, acessado em dezembro 8, 2025, [https://arxiv.org/html/2509.26449](https://arxiv.org/html/2509.26449)  
63. (PDF) Application of hypergraph theory in chemistry \- ResearchGate, acessado em dezembro 8, 2025, [https://www.researchgate.net/publication/220190361\_Application\_of\_hypergraph\_theory\_in\_chemistry](https://www.researchgate.net/publication/220190361_Application_of_hypergraph_theory_in_chemistry)  
64. Chemical Structure Elucidation from C-13 NMR Chemical Shifts: Efficient Data Processing Using Bipartite Matching and Maximal Clique Algorithms | Request PDF \- ResearchGate, acessado em dezembro 8, 2025, [https://www.researchgate.net/publication/261032071\_Chemical\_Structure\_Elucidation\_from\_C-13\_NMR\_Chemical\_Shifts\_Efficient\_Data\_Processing\_Using\_Bipartite\_Matching\_and\_Maximal\_Clique\_Algorithms](https://www.researchgate.net/publication/261032071_Chemical_Structure_Elucidation_from_C-13_NMR_Chemical_Shifts_Efficient_Data_Processing_Using_Bipartite_Matching_and_Maximal_Clique_Algorithms)  
65. NWHy: A Framework for Hypergraph Analytics: Representations, Data structures, and Algorithms \- ResearchGate, acessado em dezembro 8, 2025, [https://www.researchgate.net/publication/362495568\_NWHy\_A\_Framework\_for\_Hypergraph\_Analytics\_Representations\_Data\_structures\_and\_Algorithms](https://www.researchgate.net/publication/362495568_NWHy_A_Framework_for_Hypergraph_Analytics_Representations_Data_structures_and_Algorithms)  
66. Adjacency list \- Wikipedia, acessado em dezembro 8, 2025, [https://en.wikipedia.org/wiki/Adjacency\_list](https://en.wikipedia.org/wiki/Adjacency_list)  
67. As there are two ways to implement graphs, which way should I learn to implement basic graph algorithms? \- Quora, acessado em dezembro 8, 2025, [https://www.quora.com/As-there-are-two-ways-to-implement-graphs-which-way-should-I-learn-to-implement-basic-graph-algorithms](https://www.quora.com/As-there-are-two-ways-to-implement-graphs-which-way-should-I-learn-to-implement-basic-graph-algorithms)  
68. Let's Build a SMILES Parser in Rust \- Depth-First, acessado em dezembro 8, 2025, [https://depth-first.com/articles/2020/05/25/lets-build-a-smiles-parser-in-rust/](https://depth-first.com/articles/2020/05/25/lets-build-a-smiles-parser-in-rust/)  
69. O3AAlignMolecules.h Source File \- RDKit, acessado em dezembro 8, 2025, [https://www.rdkit.org/docs/cppapi/O3AAlignMolecules\_8h\_source.html](https://www.rdkit.org/docs/cppapi/O3AAlignMolecules_8h_source.html)  
70. C vs. C++ for performance in memory allocation \- Stack Overflow, acessado em dezembro 8, 2025, [https://stackoverflow.com/questions/2513741/c-vs-c-for-performance-in-memory-allocation](https://stackoverflow.com/questions/2513741/c-vs-c-for-performance-in-memory-allocation)  
71. nodef | Open-source projects for solving everyday challenges., acessado em dezembro 8, 2025, [https://nodef.github.io/](https://nodef.github.io/)  
72. adjacency\_list  
73. C Program to Implement Adjacency List \- GeeksforGeeks, acessado em dezembro 8, 2025, [https://www.geeksforgeeks.org/c/c-program-to-implement-adjacency-list/](https://www.geeksforgeeks.org/c/c-program-to-implement-adjacency-list/)