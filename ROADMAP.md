# Roadmap

This is the single plan of record for libsml. Completed and in-progress work is
tracked here; detailed designs live in `design/specs/` and implementation plans
in `design/plans/`. Performance numbers are only quoted from
`benchmarks/CANONICAL_RESULTS.md`.

## Now

- **Re-measure ring/full levels.** The `0x03` and `0x07` throughput levels were
  measured with the previous ring perception; re-run them on an idle machine.

## Next

- **Correctness and memory-safety fixes found by the documentation audit**
  (2026-10-13), before the repository goes public. Tracked in issues #4-#13.
  - Memory safety: `smiles_strerror` reads out of bounds for codes 402-499;
    `smiles_count_chiral_centers` indexes `seen_types[6]` with atom types past
    6; `smiles_canonicalize` can push more than `n` entries on its DFS stack
    and uses a fixed 1024-byte buffer.
  - Parser: unbalanced parentheses (`CC(C`, `CC)C`) are accepted, and no error
    code is recorded when `smiles_parse` returns NULL.
  - Properties: molecular weight ignores halogens and other elements, adds
    hydrogens to aromatic carbons and ignores bracket hydrogen counts; LogP
    never counts Cl/Br; aromatic N hydrogen inference also affects TPSA/HBD.
  - Chemistry and algorithms: R/S labels ignore CIP priorities;
    `smiles_count_chiral_centers` over-counts; `smiles_modularity` uses
    `e_c/2m`; community detection is not Louvain; substructure search misses
    matches; `smiles_canonicalize` does not emit valid SMILES.
  - i18n: pt-BR plural "aneléis"; `smiles_describe_structure` counts rings as
    `E - V + 1`, ignoring fragments.
- **First public release, `v0.1.0`**, with CHANGELOG, citation metadata and
  release notes (plan: `design/plans/2026-10-11-repo-health-ci-cleanup.md`).
- **Aromaticity model.** Stop trusting input aromaticity blindly (for example
  `c1ccc1` is anti-aromatic but stays aromatic today) and evaluate fused systems
  jointly.
- **Parser fixes.** Type the bond after a ring-closure digit between aromatic
  atoms correctly, keep a bond symbol written only on the closing ring digit
  (`C1CCC=1`), and surface error codes when `smiles_parse` returns NULL.
- **Aromaticity follow-ups.** Aliphatic NH/S in 6-rings, exocyclic C=C pi
  electrons, `C1:C:C:C:C:C1`, and TPSA of non-aromatic amide N in fused systems.
- **Parser cleanup.** Remove the write-only `current_valence` bookkeeping and the
  orphaned `MAX_VALENCE*` tables, with a before/after throughput check.
- **Scale validation** on 1B+ molecule datasets (ZINC20, Enamine REAL).

## Paused / future work

- **GNN inference with 1.58-bit (ternary) weights** for toxicity prediction.
  Paused while the papers focus on the parser; ring features changed with the
  ring perception rewrite, so any trained model must be retrained.
  Plan: `design/plans/2026-01-20-gnn-bitnet-implementation.md`.
- **VME (Vulkan GPU backend).** Out of scope for now: the measured CPU
  descriptor rate matches the fused CPU+GPU pipeline, which is transfer-bound
  (see `benchmarks/CANONICAL_RESULTS.md`). Candidate future backend for GNN
  inference.
- **Bindings.** The Python binding (`bindings/python`) exists; packaging and a
  Rust binding are future work.

## Done

- **Correct ring perception.** True minimum cycle basis (SSSR), Relevant Cycles
  and Unique Ring Families, with aromaticity and ring-size features migrated;
  0 divergences against RingDecomposerLib on ChEMBL 36
  (`design/specs/2026-10-11-ring-perception-urf-design.md`).
- **Reject multigraph SMILES** (`C11`, `C12CC12`, `C1=C1`) and unclosed ring
  closures.
- CSR graph parser with valence validation, isotopes, tetrahedral and E/Z
  stereochemistry, multi-fragment SMILES.
- Modular headers: core `smiles.h` plus opt-in `smiles_algorithms.h`,
  `smiles_properties.h`, `smiles_i18n.h`.
- Canonical, reproducible benchmarks against RDKit and OpenBabel.
- Continuous integration: gcc and clang with `-Werror`, ASan/UBSan, Valgrind,
  and LaTeX builds of the papers.
