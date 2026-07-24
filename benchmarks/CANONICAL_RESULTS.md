# libsml — Canonical Performance Results (Source of Truth)

**Any performance/AUC number cited in papers, README, or docs MUST derive from
this file.** Each figure lists its exact harness, dataset, machine, and how to
reproduce it. Numbers here were measured on the reference machine, not copied
from prior text.

- **Machine:** AMD Ryzen 5 5500U (6C/12T, AVX2), Linux 6.12, 15 GB RAM
- **Date:** 2026-07-22
- **Toolchain:** GCC (C99), benchmark flags `-O3 -march=native -DNDEBUG -flto`
  (`-fopenmp` for multi-thread), RDKit 2025.09.3 (external reference only)
- **Parser state:** post-commit `1be4b83` (`smiles_parse` default =
  `SMILES_PARSE_VALIDATE_VALENCE`)
- **Datasets:** ChEMBL 2.85M = `benchmarks/datasets/chembl/chembl_smiles_only.txt`
  (2,854,815 bare SMILES); Tox21 = `benchmarks/datasets/tox21/tox21.csv`
  (7,831 molecules, SMILES in last column). All parses below achieve 100% success.

---

## 1. The measurement ladder (what each number actually measures)

libsml exposes several distinct operations. They are NOT interchangeable; each is
labeled with exactly what it does. Historically a single fast number (the
tokenizer) was published as "the" throughput — this table prevents that.

| Stage | What it measures | Throughput | Harness |
|---|---|---|---|
| L0 — SIMD boundary scan | Find molecule boundaries only (no parse) | ~99–106 M/s | `benchmark_hybrid_full` (scan phase) |
| L1 — SWAR tokenization | Fused tokenization, **no validation, no CSR graph** | ~17.6–18.4 M/s | `benchmark_hybrid_full` |
| L2 — Parse → CSR graph | Full `smiles_parse_ex`, builds the graph | see §2 matrix | `benchmark_parse` |
| L4 — E2E GNN inference | SMILES → CSR → ternary BitNet → score | ~88.9 K/s | `gnn/tests/bench_e2e_tox21` |

**L1 (17.6M) is the "17.28M mol/s" headline.** It is real but measures only SWAR
tokenization on ChEMBL — no chemical validation and no graph construction. It must
always be labeled as such, never as parse throughput.

Reproduce L0/L1: `cd benchmarks/src && ./benchmark_hybrid_full ../datasets/chembl/chembl_smiles_only.txt`

---

## 2. Parse-throughput matrix (L2) — the honest core numbers

Single-thread and 12-thread, by validation level. `smiles_parse_ex(str, flags)`,
building the full CSR graph, malloc+free per molecule. Reproduce with
`make bench-parse` then `build/benchmarks/benchmark_parse <dataset> <flags_hex> <threads>`.
Raw log: `benchmarks/results/canonical_2026-07-22/parse_matrix.log`.

### ChEMBL 2.85M (mol/s)

| Validation level (flags) | 1 thread | 12 threads |
|---|---|---|
| Syntax only (`0x00`) | 0.814 M | 5.334 M |
| **+ Valence** (`0x01`, `smiles_parse` default) | **0.630 M** | **4.097 M** |
| + Ring perception SSSR (`0x03`) | 0.439 M | 2.853 M |
| Full: + aromaticity (`0x07`) | 0.422 M | 2.783 M |

### Tox21 7,831 (mol/s, 1 thread)

| Validation level | mol/s |
|---|---|
| Syntax only (`0x00`) | 1.333 M |
| **+ Valence** (`0x01`, default) | **1.052 M** |
| + Ring perception (`0x03`) | 0.755 M |
| Full (`0x07`) | 0.722 M |

**Dominant cost is ring perception** (SSSR): valence→rings roughly halves
throughput. This is why `smiles_parse` defaults to valence-only (fast) with
ring/aromaticity opt-in via `smiles_parse_ex(str, SMILES_PARSE_FULL_VALIDATION)`.

> Single-thread ChEMBL figures are the rock-solid core (±1% across runs). The
> 12-thread figures carry ±5% depending on background desktop load and are best
> cited as "~4.1M (valence, 12 threads)". Tox21 timings are ~6–11 ms (small
> dataset) and thus noisier; treat the ChEMBL figures as primary. Tox21 numbers
> exist for the RDKit comparison (§3), measured on the same dataset.

---

## 3. RDKit baseline and canonical speedups

RDKit 2025.09.3, Tox21 7,831, `Chem.MolFromSmiles`, median of 3 runs. Reproduce:
`cd benchmarks && python3 rdkit_baseline.py`. Log:
`benchmarks/results/canonical_2026-07-22/rdkit_baseline.log`.

| RDKit mode | mol/s |
|---|---|
| `sanitize=False` (parse, no sanitization) | 69,458 |
| `sanitize=True` (full sanitization) | 11,521 |

### The two canonical speedups (labeled, not mixed)

1. **Syntactic parse:** libsml syntax-only (1.333 M) ÷ RDKit `sanitize=False`
   (69,458) = **~19×**. Using libsml's default valence level: **~15×**.
2. **Full pipeline** (ring/aromaticity perception vs RDKit sanitization):
   libsml full `0x07` (0.722 M) ÷ RDKit `sanitize=True` (11,521) = **~63×**.

---

## 4. Correctness vs RDKit (structural agreement, not string equality)

**Methodological rule:** correctness is judged by structural agreement between
the two parsers' molecular graphs — number of heavy atoms and number of bonds
— never by comparing canonical SMILES strings. Each toolkit implements its own
canonical-SMILES algorithm, so the canonical strings legitimately differ even
for a correctly-parsed identical molecule; heavy-atom count and bond count are
toolkit-independent invariants of the same graph and are the correct basis for
comparison. Definitions aligned on both sides: libsml CSR nodes are heavy atoms
only (implicit H are not graph nodes); RDKit uses `mol.GetNumAtoms()` (heavy
atoms, no explicit Hs added) and `mol.GetNumBonds()`.

**Sample:** Tox21 (7,831 molecules) + first 100,000 lines of ChEMBL 2.85M =
107,831 molecules total. Both toolkits successfully parsed 107,819 (99.99%);
12 molecules parsed only under libsml and failed RDKit sanitization (0 parsed
only under RDKit). Reproduce:
`cd benchmarks && python3 correctness_vs_rdkit.py`. Log:
`benchmarks/results/canonical_2026-07-24/correctness.log`.

| Metric (n=107,819 both-parsed) | Agreement |
|---|---|
| Heavy-atom count, single-fragment SMILES | **100.00%** (103,739/103,739) |
| Heavy-atom count, raw (incl. multi-fragment) | 96.22% (103,739/107,819) |
| Bond count, corrected for CSR double-storage | 98.40% (106,098/107,819) |
| Bond count, raw `smiles_bond_count()` | 0.10% (104/107,819) — see caveat below |

### Discrepancy characterization (both are explained, not residual noise)

1. **Multi-fragment SMILES (`.` separator) are silently truncated.** 100% of
   the 4,080 atom-count mismatches (3.78% of the both-parsed sample) occur on
   SMILES containing `.` (salts/mixtures, e.g. `CCn1cc[n+](C)c1C.O=S(=O)([O-])C(F)(F)F`).
   libsml's main parse loop (`include/smiles.h`, the `while(1)` token loop in
   `smiles_parse`) treats `SMILES_TOKEN_DOT` identically to
   `SMILES_TOKEN_EOF` and simply `break`s, so it silently returns the graph for
   only the first fragment instead of erroring or building the full
   disconnected graph. On single-fragment SMILES (96.2% of this sample),
   heavy-atom count agreement with RDKit is **exactly 100.00%**. This is a
   real parser gap (multi-component/salt SMILES are common in ChEMBL and
   Tox21) and should be listed as a known limitation, not glossed over.

2. **`smiles_bond_count()` returns a directed-edge count, not a chemical bond
   count.** libsml's CSR stores every bond twice (once per direction, via two
   `add_edge()` calls) so that adjacency queries are O(1) in both directions;
   `graph->num_edges` (what `smiles_bond_count()` returns) is therefore
   `2 × (chemical bond count)` by design. Verified: among the 103,739
   single-fragment, atom-count-matching molecules, `smiles_bond_count()`
   equals exactly `2 × mol.GetNumBonds()` in **100.0000%** of cases — i.e. once
   this documented factor is corrected for, bond-count agreement is perfect on
   every molecule libsml parses without truncation. The residual gap between
   the corrected combined figure (98.40%) and 100% is entirely attributable to
   the truncated multi-fragment cases above (where the surviving first
   fragment's doubled bond count can coincidentally still equal
   `2 × rdkit_bonds` when the dropped fragments are unbonded counterions such
   as `Cl`, `[Na+]`, `[K+]`). **Recommendation:** either document
   `smiles_bond_count()` as returning `num_edges` (directed-edge count) and
   have callers divide by 2, or change the public function to divide
   internally — the current behavior is easy to misread as "number of bonds."

**Bottom line:** on the invariant that actually matters — chemical graph
structure for the SMILES libsml is designed to handle (single-component,
neutral-or-charged organic molecules) — libsml agrees with RDKit at 100%
across 103,739 molecules from two independent, non-cherry-picked datasets.
The two discrepancies found are both explained by identifiable,
deterministic causes (DOT-truncation on multi-fragment input; a
directed-vs-undirected edge-count convention), not by silent structural
divergence.

---

## 5. GNN toxicity AUC (Tox21) — DEFERRED (future work)

The BitNet 1.58-bit GNN and its Tox21 AUC are **out of scope for the current
parser-focused papers/thesis** and will be measured and written up in a later GNN
phase. The prior single-endpoint figure (NR-AhR ~0.898) must NOT be cited as a
12-task Tox21 result (SOTA reference for the 12-task macro-mean is ~0.83–0.85).

Note on L4 (E2E GNN inference ~88.9 K/s in §1): it is a measured parser-pipeline
throughput, but as it belongs to the deferred GNN application it is kept for
reference only and not featured in the parser papers.
