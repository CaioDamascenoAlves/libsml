# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- `SMILES_VERSION_*` macros.
- Continuous integration: unit tests with gcc and clang under ASan/UBSan, Valgrind memcheck, and LaTeX builds of the papers.

### Fixed
- Test suites that printed failures but exited with status 0 now fail the build.
- `make memcheck` runs every suite under Valgrind (previously incompatible with ASan builds).
- `make clean` no longer deletes the tracked figure `papers/sbc_article/fig_scaling.pdf`.
- Multi-fragment SMILES (`.` separator) are no longer truncated; Ga and Gd added to the element table.

### Known issues
- Ring perception returns a DFS fundamental cycle basis instead of a minimum cycle basis (SSSR); ring sizes of fused/bridged systems and rings larger than 32 atoms are wrong. A fix based on Relevant Cycles and Unique Ring Families is in progress.
- The parser accepts SMILES that produce self-bonds or duplicate bonds (`C11`, `C12CC12`, `C1=C1`), which OpenSMILES forbids.
- Aromaticity never removes aromaticity written in the input (e.g. `c1ccc1` stays aromatic).
