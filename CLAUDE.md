# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

libsml is a minimalist, high-performance SMILES (Simplified Molecular Input Line Entry System) parser implemented as a header-only C library. The project operates across three domains:
1. **C implementation** - Zero-dependency, performance-critical parsing library
2. **Technical documentation** - VitePress-based documentation site
3. **Academic research** - LaTeX papers and thesis

**Design Philosophy:**
- Zero-copy parsing with minimal allocations
- CSR (Compressed Sparse Row) graph representation for cache locality
- Data-oriented design with Structure of Arrays (SoA)
- Target performance: >1M molecules/second/core

## Development Commands

### Building and Testing
```bash
# Compile and run tests (with address/undefined behavior sanitizers)
make test

# Run tests with Valgrind for memory leak detection
make memcheck

# Compile Hybrid GPU Benchmark
cd benchmarks/src && make benchmark_hybrid_full

# Run Hybrid GPU Benchmark (SWAR tokenization ~17.6M mol/s; NOT full parse)
./benchmark_hybrid_full ../datasets/chembl/chembl_smiles_only.txt

# Clean all build artifacts
make clean
```

### Documentation
```bash
# Generate API documentation (Doxygen)
make docs-api
```

### Academic Papers
```bash
# Compile SBC conference article (LaTeX)
make papers-sbc

# Compile thesis (LaTeX)
make papers-thesis

# Compile all papers
make papers
```

## Architecture

### Header-Only Library Design
The library follows the stb-style header-only pattern, split into a lean core plus
three opt-in modules (each is header-only and independently includable):
- **`smiles.h`** (core) — types, tokenizer, parser, CSR graph, valence validation,
  ring perception (SSSR), aromaticity, memory arena. Guard: `SMILES_IMPLEMENTATION`.
- **`smiles_algorithms.h`** (opt-in) — network science on the molecular graph:
  PageRank, betweenness, clustering, community detection (Louvain), shortest paths,
  entropy, substructure search, Morgan canonicalization. Guard: `SMILES_ALGORITHMS_IMPLEMENTATION`.
- **`smiles_properties.h`** (opt-in) — physicochemical descriptors: LogP, TPSA,
  molecular weight, Lipinski, hybridization. Guard: `SMILES_PROPERTIES_IMPLEMENTATION`.
- **`smiles_i18n.h`** (opt-in) — internationalization (error strings) + accessibility
  (`smiles_describe_structure`). Guard: `SMILES_I18N_IMPLEMENTATION`.

**Deployment**: copy `smiles.h` alone to just parse SMILES into CSR graphs. Add a
module header (with its `#define ..._IMPLEMENTATION`) only when you need it — each
opt-in header `#include`s `smiles.h` for the core types. Define the IMPLEMENTATION
macros in exactly one translation unit per program (stb convention).

### Core Pipeline
```
Input SMILES String
    ↓
Tokenizer (DFA) → Zero-copy token stream
    ↓
Parser (Shunting Yard) → Syntax validation & graph construction
    ↓
Graph Builder → CSR structure
    ↓
SmilesGraph (immutable)
```

### Data Structures

**SmilesGraph (CSR format):**
- `atoms[]` - Array of atom data (type, charge, hydrogen count)
- `row_ptr[]` - CSR row pointers (size: num_atoms + 1)
- `col_indices[]` - CSR column indices (size: num_edges)
- `bond_types[]` - Bond type for each edge
- Benefits: O(1) adjacency queries, cache-friendly iteration, O(V + E) space

**Design Rationale:**
- CSR over adjacency lists for better cache locality
- SoA (Structure of Arrays) to separate hot/cold data
- Arena allocation planned for O(1) cleanup

## Code Standards

### Language and Style
- **Standard**: ANSI C99 only (no C++ features unless explicitly requested)
- **Indentation**: 4 spaces (no tabs)
- **Braces**: K&R style (opening brace on same line)
- **Naming**:
  - Functions: `snake_case` with `smiles_` prefix for public API
  - Types: `CamelCase` (e.g., `SmilesGraph`, `SmilesAtom`)
  - Constants: `SCREAMING_SNAKE_CASE` with `SMILES_` prefix
  - Private functions: `static` with descriptive names

### Documentation Requirements
All public functions must have Doxygen comments:
```c
/**
 * @brief Parse a SMILES string into a molecular graph
 * @param smiles_string Input SMILES notation (null-terminated)
 * @return Pointer to SmilesGraph or NULL on error
 * @note Caller must free graph with smiles_graph_free()
 * @complexity O(n) where n is length of input string
 */
SmilesGraph* smiles_parse(const char* smiles_string);
```

### Commit Message Format
Use conventional commits with scope:
- `feat(parser): implement ring closure detection`
- `fix(tokenizer): handle multi-char elements (Cl, Br)`
- `docs(arch): add FSM diagram for tokenizer`
- `paper(methodology): explain CSR graph structure`
- `test(parser): add edge cases for branching`

## Development Workflow

### Before Committing
- [ ] Code compiles without warnings (`-Wall -Wextra -pedantic`)
- [ ] All tests pass (`make test`)
- [ ] No memory leaks (`make memcheck`)
- [ ] Public functions have Doxygen comments
- [ ] Update ROADMAP.md / CHANGELOG.md if adding/completing major features
- [ ] Update relevant documentation if architecture changes

### Design records
Specs live in `design/specs/` and implementation plans in `design/plans/` (outside `docs/`, which is the published site).

### Test-Driven Development
1. Write test in `tests/test_main.c`
2. Implement feature in `include/smiles.h` (or the relevant opt-in module header)
3. Verify with `make test`
4. Check memory safety with `make memcheck`

### Documentation Synchronization
When completing a feature:
1. Commit the code
2. Update VitePress docs in `docs/` for user-facing changes
3. Update LaTeX papers in `papers/` for significant design decisions
4. Regenerate API docs: `make docs-api`

## Project Context

### Current Status (Ultra-Optimization Phase)
- **Performance** (Ryzen 5 5500U, see `benchmarks/CANONICAL_RESULTS.md`): SWAR tokenization ~17.6M mol/s (no graph/validation); parse→CSR up to 5.04M mol/s (12 threads, syntactic), 0.63M single-thread with default valence validation; ~19× (syntactic) to ~59× (full) faster than RDKit; ~22× vs OpenBabel. Ring-perception/full levels pending re-measurement after the SSSR/URF fix.
- **VME Engine**: Operational Vulkan compute core for molecular descriptors.
- **Parallel SIMD Scan**: 100M mol/s IO scan speed using AVX2.
- **SWAR Fusion**: Vectorized parsing integrated with GPU bridge (Zero-copy).
- **Academic Status**: Thesis and SBC paper updated with peak performance results.

### Key Gaps to Address
1. **GNN Inference**: Implement 1.58-bit Graph Neural Networks for toxicity prediction.
2. **Connectivity**: SIMD bitmask generation implemented (generate_chunk_masks_fused). Hybrid pipeline: LUT inline for short molecules, bit-scan for long. Full parallelization limited by sequential ring/branch dependencies.
3. **Huge Scale**: Validate on 1B+ molecule datasets (ZINC20/Enamine).

### Academic Context
- **SBC Article**: 14-page conference paper (Related Work section complete)
- **Thesis**: Literature review complete, methodology in progress
- **References**: Follow ABNT (Brazilian) standards for citations

## AI Assistant Guidelines

### Tone and Communication
- **Language**: Portuguese (Brazil) for explanations, English for code/comments/commits
- **Tone**: Formal, academic, pragmatic, extremely technical
- **NO EMOJIS**: Never use emojis in any output
- Focus on technical accuracy over conversational polish

### Code Modifications
- ALWAYS read files before suggesting modifications
- Prefer editing existing code over creating new files
- Do NOT add features beyond what is requested
- Do NOT over-engineer solutions
- Keep implementations minimal and focused
- Avoid premature abstractions

### Key Principles
- **Zero-copy**: Avoid unnecessary string copies, use pointers to input
- **Memory safety**: Validate all buffer accesses, document pointer ownership
- **Performance**: Document Big O complexity for critical functions
- **Simplicity**: One function, one purpose

### References
- **SMILES Specification**: OpenSMILES v1.0 (http://opensmiles.org/)
- **CSR Format**: Buluç et al. 2009, "Parallel sparse matrix-vector and matrix-transpose-vector multiplication using compressed sparse blocks"
- **C Standards**: K&R "The C Programming Language"
- **Algorithms**: Cormen et al. "Introduction to Algorithms"
