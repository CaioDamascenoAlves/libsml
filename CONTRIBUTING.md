# Contributing to libsml

Thank you for your interest in libsml. This guide covers code, documentation
and research contributions.

## Principles

1. **Quality over quantity.** One well-tested, documented function beats ten
   incomplete ones.
2. **Academic rigor.** Every design decision should be justifiable in a paper,
   and every performance number must name its harness, dataset and machine
   (see `benchmarks/CANONICAL_RESULTS.md`).
3. **Performance matters, correctness first.** A faster wrong answer is a bug.

## Getting started

```bash
git clone https://github.com/CaioDamascenoAlves/libsml.git
cd libsml
make test       # all suites, ASan + strict UBSan; must pass before you start
make memcheck   # every suite under Valgrind, without sanitizers
```

libsml is header-only: the core lives in `include/smiles.h`, with opt-in
modules `smiles_algorithms.h`, `smiles_properties.h` and `smiles_i18n.h`.

## Workflow

1. For non-trivial changes, open an issue first to discuss the approach.
2. Create a descriptive branch, e.g. `fix/ring-closure-duplicate-bond`.
3. Use test-driven development:
   1. write a test in `tests/unit/` and watch it fail;
   2. implement the change in the relevant header;
   3. run `make test` and `make memcheck`.
4. Open a pull request against `master`. CI must be green
   (gcc and clang with `-Werror`, sanitizers, Valgrind).

## Code style

- ANSI C99 only (`-std=c99 -Wall -Wextra -pedantic`, no warnings).
- 4-space indentation, no tabs; K&R braces (opening brace on the same line).
- Public functions: `snake_case` with the `smiles_` prefix. Types: `CamelCase`
  (`SmilesGraph`). Constants: `SCREAMING_SNAKE_CASE` with the `SMILES_` prefix.
- Private functions are `static` and descriptively named.
- Empty parameter lists are written `(void)`.
- Zero-copy where possible; validate every buffer access and document pointer
  ownership.

Every public function needs a Doxygen comment with `@brief`, `@param`,
`@return` and `@complexity`:

```c
/**
 * @brief Parse a SMILES string into a molecular graph
 * @param smiles_string Input SMILES notation (null-terminated)
 * @return Pointer to SmilesGraph or NULL on error
 * @note Caller must free graph with smiles_graph_free()
 * @complexity O(n) where n is the length of the input string
 */
SmilesGraph* smiles_parse(const char* smiles_string);
```

Comments explain *why*, not *what*.

## Tests

- Every feature and every bug fix comes with a test in `tests/unit/`.
- A failing test must make the program exit with a non-zero status (CI only
  sees exit codes). Printing `[FAIL]` is not enough.
- New suites must be added to both the `test` target and `MEMCHECK_TESTS` in
  the `Makefile`.
- Cover error paths, not only the happy path.

## Commits

Use [Conventional Commits](https://www.conventionalcommits.org/) with a scope:

```
feat(parser): implement ring closure detection
fix(tokenizer): handle multi-char elements (Cl, Br)
docs(arch): add FSM diagram for tokenizer
test(parser): add edge cases for branching
paper(methodology): explain CSR graph structure
```

## Pull requests

Before requesting review:

- [ ] `make test` and `make memcheck` pass
- [ ] No compiler warnings
- [ ] Public functions documented (Doxygen, with complexity)
- [ ] `CHANGELOG.md` updated under `[Unreleased]`
- [ ] Documentation updated when behavior changes (`docs/`, `ROADMAP.md`)
- [ ] Performance claims include harness, dataset and machine

## Benchmarks and research

- Benchmark programs live in `benchmarks/src/`; canonical numbers and their
  methodology are in `benchmarks/CANONICAL_RESULTS.md`. Provide raw data and
  describe the methodology for any new measurement.
- Design decisions go in `design/specs/` and implementation plans in
  `design/plans/`.
- References for papers go in `papers/bib/references.bib`.

## Reporting bugs and vulnerabilities

- Bugs and feature requests: use the issue templates.
- Security vulnerabilities (for example a crafted SMILES that causes memory
  corruption): follow [SECURITY.md](SECURITY.md) and do not open a public issue.

## Code of conduct

Participation in this project is governed by the
[Code of Conduct](CODE_OF_CONDUCT.md).
