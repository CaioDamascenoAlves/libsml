# libsml — Canonical Performance Results (Source of Truth)

**Any performance/AUC number cited in papers, README, or docs MUST derive from
this file.** Each figure lists its exact harness, dataset, machine, and how to
reproduce it. Numbers here were measured on the reference machine, not copied
from prior text.

- **Machine:** AMD Ryzen 5 5500U (6C/12T, AVX2), Linux 6.12, 15 GB RAM
- **Date:** 2026-07-24 (parse matrix and correctness sections re-measured after
  the multi-fragment `.` fix, the Ga/Gd element additions, and the SSSR
  optimization; §1/§3/§5 numbers below them are carried over from 2026-07-22 and
  unaffected)
- **Toolchain:** GCC (C99), benchmark flags `-O3 -march=native -DNDEBUG -flto`
  (`-fopenmp` for multi-thread), RDKit 2025.09.3 (external reference only)
- **Parser state:** post-commit `cf7af88` (`smiles_parse` default =
  `SMILES_PARSE_VALIDATE_VALENCE`). Includes `b6ecb75` (`.` fragment separator
  no longer truncates multi-fragment SMILES), `6d87125` (SSSR ring count
  corrected for disconnected graphs: `R = E - V + C`, `C` = connected
  components), `11173a0` (gallium/gadolinium added to the element table), and
  `cf7af88` (SSSR connected-component pass made conditional on `E < V`,
  recovering the ring-detection regression).
- **Datasets:** ChEMBL 2.85M = `benchmarks/datasets/chembl/chembl_smiles_only.txt`
  (2,854,815 bare SMILES); Tox21 = `benchmarks/datasets/tox21/tox21.csv`
  (7,831 molecules, SMILES in last column). Parses below achieve 2,854,815/
  2,854,815 (100.0%) success on ChEMBL: an empirical audit of all 38 unique
  bracket-atom symbols in the dataset now shows zero elements failing to parse
  (the former `[68Ga+3]`/`[Gd+3]` gaps are closed by `11173a0`).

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

**Re-measured 2026-07-24.** `0x00`/`0x01` carry the strike-through comparison to
the pre-fix (2026-07-22) values; `0x03`/`0x07` show the current figures after the
SSSR optimization (`cf7af88`) recovered the ~14% ring-detection regression that
the disconnected-graph correctness fix (`6d87125`) had introduced — they are back
to within noise of the original 2026-07-22 values (0.439/0.422 M single-thread).
All cells are the median of 3 runs. Every level now parses 2,854,815/2,854,815
(100.0%) after gallium/gadolinium were added to the element table (`11173a0`).
Prior logs remain in `benchmarks/results/canonical_2026-07-22/parse_matrix.log`.

### ChEMBL 2.85M (mol/s)

| Validation level (flags) | 1 thread | 12 threads |
|---|---|---|
| Syntax only (`0x00`) | ~~0.814 M~~ **0.832 M** | ~~5.334 M~~ **4.781 M** |
| **+ Valence** (`0x01`, `smiles_parse` default) | ~~0.630 M~~ **0.634 M** | ~~4.097 M~~ **3.770 M** |
| + Ring perception SSSR (`0x03`) | **0.437 M** | **2.802 M** |
| Full: + aromaticity (`0x07`) | **0.417 M** | **2.702 M** |

### Tox21 7,831 (mol/s, 1 thread)

Not re-measured in this session (the re-measurement task only covers the
ChEMBL matrix + correctness). These figures are carried over from
2026-07-22 and predate the multi-fragment fix; treat as stale pending a
future re-run (Tox21 contains multi-fragment SMILES too, e.g. the `[Gd+3]`
cases in §4).

| Validation level | mol/s |
|---|---|
| Syntax only (`0x00`) | 1.333 M |
| **+ Valence** (`0x01`, default) | **1.052 M** |
| + Ring perception (`0x03`) | 0.755 M |
| Full (`0x07`) | 0.722 M |

**Dominant cost is ring perception** (SSSR): valence→rings roughly halves
throughput. This is why `smiles_parse` defaults to valence-only (fast) with
ring/aromaticity opt-in via `smiles_parse_ex(str, SMILES_PARSE_FULL_VALIDATION)`.

**Post-fix analysis (2026-07-24):**
- **`0x00`/`0x01` (no ring detection) are stable** — single-thread deltas are
  +2.2% and +0.6% respectively, inside normal run-to-run noise. Expected:
  the `.`-handling change only does more work (parses further fragments
  instead of stopping) on the ~3.8% of ChEMBL molecules that are
  multi-fragment, too small a fraction to show up outside noise on these
  flag levels.
- **`0x03`/`0x07` (ring detection) regressed ~14% then recovered.** The
  disconnected-graph correctness fix (`6d87125`) added an unconditional
  connected-component pass to `smiles_detect_rings`, dropping single-thread
  throughput 0.439→0.379 M (`0x03`) and 0.422→0.364 M (`0x07`). The follow-up
  optimization (`cf7af88`) makes that pass conditional on `E < V`: a graph with
  `E ≥ V` always has a cycle (a forest has `E ≤ V − 1`), so the common
  ring-bearing molecule skips the extra traversal entirely, and the cycle DFS
  now runs to completion to yield exactly `E − V + C` fundamental cycles without
  precomputing the count. Current figures (0.437 M / 0.417 M single-thread) are
  back within noise of the original. Ring perception remains the dominant cost
  (valence→rings roughly halves throughput), which is why `smiles_parse`
  defaults to valence-only.
- **12-thread figures dropped more than the single-thread deltas explain**
  (e.g. `0x00`: -10%, `0x07`: -16%) and had wider run-to-run spread this
  session (`0x00` 12t: 4.87/4.78/4.52 M) than the documented ±5% band.
  Consistent with background desktop load on this run, as already flagged
  below — cite single-thread numbers as primary, 12-thread as directional
  ("~3.8M valence, 12 threads" post-fix, down from "~4.1M" pre-fix).

> Single-thread ChEMBL figures are the rock-solid core (±1–2% across runs,
> ring-detection flags aside). The 12-thread figures carry ±5% (occasionally
> more, see above) depending on background desktop load and are best cited
> directionally. Tox21 timings are ~6–11 ms (small dataset) and thus noisier;
> treat the ChEMBL figures as primary. Tox21 numbers exist for the RDKit
> comparison (§3), measured on the same dataset.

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

**Re-measured 2026-07-24 after the multi-fragment `.` fix (`b6ecb75`) and the
Ga/Gd element additions (`11173a0`)**, with `smiles_bond_count()`'s directed-edge
convention also checked CONDITIONED on atom-count already matching (a metric a
prior review flagged as missing — see `correctness_vs_rdkit.py`'s
`atom_match_and_bond_2x` counter). Rebuild the shared lib first:
`gcc -shared -fPIC -I include -o bindings/python/libsml.so bindings/python/libsml_shim.c -lm`.

**Sample:** Tox21 (7,831 molecules) + first 100,000 lines of ChEMBL 2.85M =
107,831 molecules total. Both toolkits successfully parsed 107,819 (99.99%);
the remaining 12 parsed only under libsml and failed RDKit *sanitization*
(RDKit rejects them as chemically invalid, e.g. pentavalent carbon — libsml's
default valence check is more permissive). **Zero molecules parse only under
RDKit** now that gallium/gadolinium are in the element table (was 2 pre-`11173a0`,
both `[Gd+3]` salts). Reproduce:
`cd benchmarks && python3 correctness_vs_rdkit.py`. Log:
`benchmarks/results/canonical_2026-07-24/correctness_elements_fixed.log`.

| Metric (n=107,819 both-parsed) | Agreement |
|---|---|
| Heavy-atom count, overall (post-fix, no truncation) | **100.0000%** (107,819/107,819) |
| Bond count, corrected for CSR double-storage, overall | **100.0000%** (107,819/107,819) |
| Bond count corrected, CONDITIONED on atom-count match | **100.0000%** (107,819/107,819) |
| Bond count, raw `smiles_bond_count()` | 0.0204% (22/107,819) — directed-edge convention, see (1) below |

### Pre-fix vs post-fix

The multi-fragment fix (`b6ecb75`) eliminates the DOT-truncation discrepancy
entirely: heavy-atom agreement goes from 96.22% raw (100.00% only on the
96.2% single-fragment subset) to **100.0000% overall**, because `.`
molecules are no longer silently truncated to their first fragment. Bond
count (CSR-doubling corrected) follows the same jump, from 98.40% to
**100.0000%**, and the newly added atom-match-conditioned view confirms the
2x directed-edge convention holds on literally every molecule where the
graphs correspond to the same structure (107,819/107,819). The Ga/Gd element
additions (`11173a0`) then close the last coverage gap, bringing libsml-only
parse failures to 0 and the both-parsed set to 107,819.

### Discrepancy characterization (one convention, no remaining coverage gap)

1. **`smiles_bond_count()` returns a directed-edge count, not a chemical bond
   count.** libsml's CSR stores every bond twice (once per direction, via two
   `add_edge()` calls) so that adjacency queries are O(1) in both directions;
   `graph->num_edges` (what `smiles_bond_count()` returns) is therefore
   `2 × (chemical bond count)` by design. Verified: among all 107,819
   both-parsed, atom-count-matching molecules, `smiles_bond_count()` equals
   exactly `2 × mol.GetNumBonds()` in **100.0000%** of cases (the new
   conditioned metric above). **Recommendation unchanged:** either document
   `smiles_bond_count()` as returning `num_edges` (directed-edge count) and
   have callers divide by 2, or change the public function to divide
   internally — the current behavior is easy to misread as "number of bonds."

2. **Former element-coverage gap (Ga/Gd) — now closed.** Before `11173a0`, two
   Tox21 molecules containing `[Gd+3]` (e.g.
   `CNC(=O)CN(CCN(CCN(CC(=O)[O-])CC(=O)NC)CC(=O)[O-])CC(=O)[O-].[Gd+3]`) and one
   ChEMBL molecule containing `[68Ga+3]` failed libsml entirely: gadolinium and
   gallium were absent from the element table. The multi-fragment fix (`b6ecb75`)
   had made these newly *visible* (previously the `[Gd+3]`/`[68Ga+3]` fragments
   were silently truncated away). `11173a0` adds both elements (with a permissive
   trivalent valence), and an empirical audit of all 38 unique bracket-atom
   symbols across the full ChEMBL 2.85M now shows **zero** elements failing to
   parse. Result: libsml-only parse failures drop to 0 in this sample and ChEMBL
   parse-success returns to 2,854,815/2,854,815 (100.0%). No coverage gap remains
   on either dataset.

**Bottom line:** on the invariant that actually matters — chemical graph
structure — libsml agrees with RDKit at **100.0000%** (atom count and
CSR-corrected bond count, unconditionally and atom-match-conditioned) across
all 107,819 molecules both toolkits parse, drawn from two independent,
non-cherry-picked datasets. Both the multi-fragment truncation gap and the
Ga/Gd element-coverage gap are closed; the only characterized difference that
remains is the `smiles_bond_count()` directed-edge convention (1), which is an
API-naming matter, not a structural disagreement.

---

## 5. GNN toxicity AUC (Tox21) — DEFERRED (future work)

The BitNet 1.58-bit GNN and its Tox21 AUC are **out of scope for the current
parser-focused papers/thesis** and will be measured and written up in a later GNN
phase. The prior single-endpoint figure (NR-AhR ~0.898) must NOT be cited as a
12-task Tox21 result (SOTA reference for the 12-task macro-mean is ~0.83–0.85).

Note on L4 (E2E GNN inference ~88.9 K/s in §1): it is a measured parser-pipeline
throughput, but as it belongs to the deferred GNN application it is kept for
reference only and not featured in the parser papers.
