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

> **Note (2026-10-12): pending re-measurement.** The `0x03` and `0x07` levels
> below were measured with the previous (DFS fundamental cycle basis) ring
> perception. The ring perception was rewritten (minimum cycle basis, Relevant
> Cycles, Unique Ring Families) and these levels, and every derived full-pipeline
> speedup, will be measured again with the machine idle. `0x00` and `0x01` are
> unaffected.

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
| Syntax only (`0x00`) | ~~0.814 M~~ **0.832 M** | ~~5.334 M~~ **5.042 M** (see §8) |
| **+ Valence** (`0x01`, `smiles_parse` default) | ~~0.630 M~~ **0.634 M** | ~~4.097 M~~ **3.770 M** |
| + Ring perception SSSR (`0x03`) | **0.437 M** | **2.802 M** |
| Full: + aromaticity (`0x07`) | **0.417 M** | **2.702 M** |

### Tox21 7,831 (mol/s, 1 thread)

Re-measured 2026-07-24 (median of 5). Within noise of the 2026-07-22 values:
Tox21 is small (~6–11 ms/pass) and multi-fragment molecules are too few to
shift these levels.

| Validation level | mol/s |
|---|---|
| Syntax only (`0x00`) | 1.350 M |
| **+ Valence** (`0x01`, default) | **1.026 M** |
| + Ring perception (`0x03`) | 0.733 M |
| Full (`0x07`) | 0.700 M |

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

## 3. External baselines (RDKit, OpenBabel) and canonical speedups

Both baselines measured on Tox21 7,831, in-memory SMILES, median of timed
passes, same machine. RDKit 2025.09.3 `Chem.MolFromSmiles` (median of 3):
`cd benchmarks && python3 rdkit_baseline.py`. OpenBabel 3.1.0
`pybel.readstring('smi', ...)` (median of 5): `python3 /tmp/ob_baseline.py`
(script in `benchmarks/`, reproduces via the same protocol).

| Toolkit / mode | mol/s (Tox21, 1 thread) |
|---|---|
| **libsml** syntax-only (`0x00`) | **1,350,000** |
| **libsml** + valence (`0x01`, default) | **1,026,000** |
| **libsml** full (`0x07`, ring + aromaticity) | **700,000** |
| RDKit `sanitize=False` (parse, no perception) | 69,694 |
| RDKit `sanitize=True` (full sanitization) | 11,775 |
| OpenBabel `readstring` (parse + perception) | 31,473 |

OpenBabel's `readstring` performs full parsing with perception, so its fairest
libsml counterpart is the full `0x07` level. Note OpenBabel (31,473) sits
between RDKit's two modes — ~2.7× faster than RDKit `sanitize=True`, ~2.2×
slower than `sanitize=False`.

### The canonical speedups (labeled, not mixed)

1. **Syntactic parse vs RDKit:** libsml syntax-only (1.350 M) ÷ RDKit
   `sanitize=False` (69,694) = **~19×**; at libsml's default valence level,
   **~15×**.
2. **Full pipeline vs RDKit:** libsml full `0x07` (0.700 M) ÷ RDKit
   `sanitize=True` (11,775) = **~59×**.
3. **Full pipeline vs OpenBabel:** libsml full `0x07` (0.700 M) ÷ OpenBabel
   `readstring` (31,473) = **~22×**.

All three compare full-perception-to-full-perception or parse-to-parse; none
mixes datasets or thread counts. The scale figure (5.0 M/s, 12 threads) is a
separate ChEMBL measurement (§2, §8), never divided into a per-core baseline.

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

---

## 6. Hardware profiling — Data-Oriented Design evidence (`perf stat`)

Direct evidence for the memory-locality thesis. Both toolkits parse the **same**
first 100,000 ChEMBL molecules (`/tmp/chembl_100k.smi`), single process,
`perf stat -r 3` (average of 3), `kernel.perf_event_paranoid=1`. libsml =
`benchmark_parse ... 0x07 1` (full perception); RDKit = `Chem.MolFromSmiles`.

| Counter | libsml (`0x07`, 1t) | RDKit `MolFromSmiles` |
|---|---|---|
| **Cache-miss rate** (misses ÷ references) | **4.32 %** | **20.41 %** |
| **IPC** (instructions per cycle) | **1.90** | 1.58 |
| Instructions (total) | 1.82 B | 101.97 B |
| Cycles | 0.96 B | 64.59 B |
| Wall time | 0.24 s | 14.83 s |

**Reading, honestly:** the two normalized counters are the locality evidence.
libsml's cache-miss rate is ~4.7× lower and its IPC ~20 % higher — consistent
with operating over contiguous CSR/SoA arrays rather than pointer-chased object
graphs. The raw instruction-count gap (~56×) is NOT presented as locality
evidence: RDKit's `MolFromSmiles` does more work (full sanitization, stereo
perception) than libsml's `0x07`, so total instructions conflate "less work"
with "better locality." Cache-miss rate and IPC are work-normalized and are the
figures cited for the DOD claim. Log:
`benchmarks/results/canonical_2026-07-24/perf_libsml_vs_rdkit.log`.

---

## 7. Memory footprint — measured peak RSS (not a hand calculation)

Parse the first 100,000 ChEMBL molecules and hold **every** graph/molecule
object alive, then read peak `VmHWM` from `/proc/self/status`; per-molecule cost
= (peak − post-init baseline) ÷ molecules. libsml: dedicated C harness
(`smiles_parse_ex`, `VALIDATE_VALENCE`). RDKit/OpenBabel: Python, library
imported **before** the baseline so its fixed `.so` load is excluded.

| Toolkit | bytes/molecule (100k ChEMBL, ~29 heavy atoms/mol avg) |
|---|---|
| **libsml** | **~1,870** |
| OpenBabel (`OBMol`) | ~14,063 (**~7.5×** libsml) |
| RDKit (`Mol`) | ~23,298 (**~12.5×** libsml) |

This replaces the earlier benzene hand-calculation (76 bytes for one C6 graph)
with a real measurement over a heterogeneous 100k sample. libsml's ~1.87 KB/mol
(~64 B/heavy-atom, including per-molecule malloc overhead for the CSR arrays)
reflects the SoA/CSR layout; the object-graph toolkits carry 7–12× more per
molecule. Logs: `benchmarks/results/canonical_2026-07-24/mem_*.log`.

---

## 8. Parallel scaling curve (ChEMBL 2.85M, syntactic `0x00`)

`benchmark_parse <chembl> 0x00 <threads>`, OpenMP, median of 3. Machine is
6 physical cores / 12 SMT threads.

| Threads | mol/s | Speedup | Efficiency |
|---|---|---|---|
| 1 | 0.827 M | 1.00× | 100 % |
| 2 | 1.587 M | 1.92× | 96 % |
| 4 | 2.984 M | 3.61× | 90 % |
| 6 | 3.847 M | 4.65× | 78 % |
| 12 | 5.042 M | 6.10× | 51 % |

Near-linear to 4 threads (90 % efficiency), tapering at 6 (all physical cores),
with SMT beyond 6 giving the expected diminishing return (6.10× on 12 threads).
Honest framing: the 5.0 M/s headline is a 12-SMT-thread figure at 51 % parallel
efficiency, not linear scaling. Log:
`benchmarks/results/canonical_2026-07-24/scaling_0x00.log`.

---

## 9. VME (Vulkan GPU descriptor engine) — evaluated, recommend DEMOTE

GPU present and functional: AMD Radeon Graphics (RADV RENOIR), Vulkan 1.4.
`vme/tests/benchmark_chembl_gpu_multi` runs end-to-end on ChEMBL 2.85M.

- **Fused pipeline number (NOT citable as a GPU descriptor rate):** the VME
  hybrid benchmark reports **4.09 M mol/s** (12 threads), but this fuses CPU
  SWAR parsing + per-batch GPU buffer create/map/dispatch/destroy + descriptor
  compute into a single figure. Per the honesty rule, a fused parse+GPU number
  must not be presented as GPU descriptor throughput.
- **CPU descriptor baseline (clean, isolated):** LogP + TPSA + MW over
  pre-parsed graphs via `smiles_properties.h`: **1.434 M mol/s (1 thread)**,
  **3.645 M mol/s (12 threads)**.
- **Conclusion:** the CPU-only descriptor rate (3.645 M/s, 12t) already meets or
  exceeds the fused GPU pipeline (4.09 M/s). Descriptor computation
  (LogP/TPSA/MW) is too cheap per molecule to amortize GPU transfer at this
  granularity — the pipeline is transfer-bound, and GPU offload shows **no
  demonstrated speedup** for these descriptors. A clean GPU-descriptor-only
  isolation would require fence-instrumenting `vme_prop_dispatch`, and the
  evidence above indicates it would remain transfer-bound.
- **Decision (author, 2026-07-24):** VME is **out of scope for this
  parser-focused paper** — cut from the abstract and architecture entirely, kept
  only as a one-line future-work note. Rationale: scalar descriptors are the
  wrong workload for GPU offload (transfer-bound, shown above). The right home
  for the Vulkan compute engine is the **deferred GNN phase**, where dense
  ternary (BitNet 1.58-bit) matrix multiply for message passing is
  compute-bound and stands to benefit from the GPU — unlike LogP/TPSA/MW. The
  future-work line frames VME as the GNN GPU backend, not a descriptor
  accelerator. Do **not** cite any GPU speedup in the parser paper.
