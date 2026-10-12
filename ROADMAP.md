# Roadmap

This is the single plan of record for libsml. Completed and in-progress work is
tracked here; detailed designs live in `design/specs/` and implementation plans
in `design/plans/`. Performance numbers are only quoted from
`benchmarks/CANONICAL_RESULTS.md`.

## Now

- **Correct ring perception.** Replace the DFS fundamental cycle basis with a
  minimum cycle basis (SSSR), Relevant Cycles and Unique Ring Families, and
  migrate aromaticity and ring-size features to them.
  Design: `design/specs/2026-10-11-ring-perception-urf-design.md`.
- **Reject multigraph SMILES** (`C11`, `C12CC12`, `C1=C1`), which OpenSMILES
  forbids (part of the ring perception work).
- **Re-measure** the ring-perception and full-validation throughput levels after
  the fix, on an idle machine.

## Next

- **First public release, `v0.1.0`**, with CHANGELOG, citation metadata and
  release notes (plan: `design/plans/2026-10-11-repo-health-ci-cleanup.md`).
- **Aromaticity model.** Stop trusting input aromaticity blindly (for example
  `c1ccc1` is anti-aromatic but stays aromatic today) and evaluate fused systems
  jointly.
- **Parser cleanup.** Remove the write-only `current_valence` bookkeeping and the
  orphaned `MAX_VALENCE*` tables, with a before/after throughput check.
- **Scale validation** on 1B+ molecule datasets (ZINC20, Enamine REAL).

## Paused / future work

- **GNN inference with 1.58-bit (ternary) weights** for toxicity prediction.
  Paused while the papers focus on the parser; ring features will change after
  the ring perception fix, so any trained model must be retrained.
  Plan: `design/plans/2026-01-20-gnn-bitnet-implementation.md`.
- **VME (Vulkan GPU backend).** Out of scope for now: the measured CPU
  descriptor rate matches the fused CPU+GPU pipeline, which is transfer-bound
  (see `benchmarks/CANONICAL_RESULTS.md`). Candidate future backend for GNN
  inference.
- **Bindings.** The Python binding (`bindings/python`) exists; packaging and a
  Rust binding are future work.

## Done

- CSR graph parser with valence validation, isotopes, tetrahedral and E/Z
  stereochemistry, multi-fragment SMILES.
- Modular headers: core `smiles.h` plus opt-in `smiles_algorithms.h`,
  `smiles_properties.h`, `smiles_i18n.h`.
- Canonical, reproducible benchmarks against RDKit and OpenBabel.
- Continuous integration: gcc and clang with `-Werror`, ASan/UBSan, Valgrind,
  and LaTeX builds of the papers.
