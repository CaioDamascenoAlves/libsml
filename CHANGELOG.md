# Changelog

All notable changes to this project are documented in this file.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.0] - 2026-10-13

First public release: header-only C99 SMILES parser producing CSR molecular
graphs, with valence validation, ring perception, aromaticity and the opt-in
`smiles_algorithms.h`, `smiles_properties.h` and `smiles_i18n.h` modules. The
entries below record the changes made while preparing the release.

### Added
- `SMILES_VERSION_*` macros.
- Continuous integration: unit tests with gcc and clang under ASan/UBSan, Valgrind memcheck, and LaTeX builds of the papers.
- Unique Ring Families API: `smiles_urf_count`, `smiles_urf_size`, `smiles_urf_atoms`, `smiles_urf_bonds`, `smiles_urf_cycle_count`, `smiles_atom_urfs`, `smiles_atom_smallest_ring`, `smiles_bond_smallest_ring`, `smiles_urf_enumerate_cycles` (streams cycles in O(n) memory), `smiles_aromaticity_is_approximate`.
- `SMILES_MALLOC/CALLOC/REALLOC/FREE` allocator hooks.
- `SMILES_ERR_DUPLICATE_BOND` (205) and `SMILES_ERR_SELF_BOND` (206).
- `NOTICE` with third-party attribution (RingDecomposerLib regression graphs).

### Fixed
- Test suites that printed failures but exited with status 0 now fail the build.
- `make memcheck` runs every suite under Valgrind (previously incompatible with ASan builds).
- `make clean` no longer deletes the tracked figure `papers/sbc_article/fig_scaling.pdf`.
- Multi-fragment SMILES (`.` separator) are no longer truncated; Ga and Gd added to the element table.
- Ring perception now returns a true minimum cycle basis (SSSR), deterministic and atom-order independent up to Weisfeiler-Lehman symmetry. Rings larger than 32 atoms are no longer dropped (no limits on ring size or count), no ring pool is leaked when no ring was recorded, and the decomposition is iterative (no stack overflow on huge chains). Validated against RingDecomposerLib on ChEMBL 36 with 0 divergences (`benchmarks/results/ring_oracle_2026-10-12/`).
- The parser rejects self-bonds, duplicate bonds and unclosed ring closures (`C11`, `C12CC12`, `C1=C1`), as OpenSMILES requires; no ChEMBL molecule is affected.
- Hückel candidate rings now require sp2-capable atoms (a carbon needs a double bond to a ring neighbour in the cycle; saturated carbons disqualify the ring). This fixes a latent bug that the previous incorrect ring basis hid.

### Changed
- Aromaticity is evaluated on the relevant cycles (sizes 3-8) of every Unique Ring Family. Aromatic-atom agreement with RDKit on ChEMBL 36 rose from 95.57% to 99.84%.
- GNN ring features use exact smallest rings; models trained on the old features must be retrained. `gnn/training/extract_features.c` builds again.
- `SmilesGraph` gained a `ring_info` field; recompile any code built against the previous layout.
- Throughput of the ring perception and full validation levels (`0x03`, `0x07`) was measured with the previous implementation and is pending re-measurement.

### Known issues
- Aromaticity never removes aromaticity written in the input (e.g. `c1ccc1` stays aromatic).
- `C1:C:C:C:C:C1` (explicit aromatic bonds between aliphatic carbons) is no longer perceived as aromatic (RDKit: aromatic).
- Aliphatic NH/S in 6-membered rings are counted by the pyridine rule; an exocyclic C=C contributes 0 pi electrons (1,751 ChEMBL molecules differ from RDKit).
- The bond right after a ring-closure digit between aromatic atoms is typed single, and a bond symbol written only on the closing ring digit is dropped (`C1CCC=1` has no double bond), so aromaticity depends on how the SMILES is written for about 0.15% of molecules. The parser also does not surface error codes when it returns NULL.
- TPSA of a non-aromatic amide N in fused systems differs from RDKit.

[Unreleased]: https://github.com/CaioDamascenoAlves/libsml/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/CaioDamascenoAlves/libsml/releases/tag/v0.1.0
