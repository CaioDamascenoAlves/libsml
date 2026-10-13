# Performance Benchmarks

> **Parse → CSR graph**: up to 5.0M mol/s (12 threads), 0.83M mol/s (1 thread)
> **Hardware**: AMD Ryzen 5 5500U (6 cores / 12 threads, AVX2), 15 GB RAM, Linux 6.12 · **Toolchain**: GCC `-O3 -march=native -DNDEBUG -flto` · **Dataset**: ChEMBL 36 (2,854,815 molecules)
> Every number on this page comes from [`benchmarks/CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md), which lists the harness and the command to reproduce it.

## Parsing Throughput

Full parsing into a CSR molecular graph (`smiles_parse_ex`, malloc + free per molecule) reaches **0.83M mol/s on one thread** and up to **5.0M mol/s on 12 threads** at the syntactic level. The default `smiles_parse` adds valence validation (0.63M mol/s single-thread). The whole ChEMBL set (2.85M molecules) is parsed to CSR in ~0.57 s on 12 threads.

## Throughput by stage (ChEMBL 2.85M, 100% parse success)

| Validation level (flags) | 1 thread | 12 threads |
|--------------------------|----------|------------|
| Syntax only (`0x00`) | 0.83M mol/s | **5.04M mol/s** |
| + Valence (`0x01`, `smiles_parse` default) | 0.63M mol/s | 3.77M mol/s |
| + Ring perception (`0x03`) † | 0.44M mol/s | 2.80M mol/s |
| Full: + aromaticity (`0x07`) † | 0.42M mol/s | 2.70M mol/s |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

Single-thread figures are stable (±1–2% across runs); 12-thread figures carry ±5% and are best read directionally.

Reproduce: `make bench-parse`, then `build/benchmarks/benchmark_parse <dataset> <flags_hex> <threads>`.

### Parallel scaling (syntactic `0x00`)

| Threads | mol/s | Speedup | Efficiency |
|---------|-------|---------|------------|
| 1 | 0.827M | 1.00× | 100% |
| 2 | 1.587M | 1.92× | 96% |
| 4 | 2.984M | 3.61× | 90% |
| 6 | 3.847M | 4.65× | 78% |
| 12 | 5.042M | 6.10× | 51% |

Scaling is near-linear up to 4 threads and tapers once all 6 physical cores are busy; the 12-thread figure relies on SMT and runs at 51% parallel efficiency.

### Experimental SWAR tokenizer (not parse throughput)

The experimental pipeline in `vme/` (not part of the headers) includes a SWAR tokenizer that reaches ~17.6–18.4M mol/s and a SIMD boundary scan at ~99–106M mol/s, both measured by `benchmarks/src/benchmark_hybrid_full` (4 OpenMP threads). The tokenizer does **no chemical validation and builds no graph**, so these figures must never be compared with the parse rows above.

## Dataset: Tox21

Tox21 (7,831 molecules, single thread, median of 5):

| Validation level | mol/s |
|------------------|-------|
| Syntax only (`0x00`) | 1,350,000 |
| + Valence (`0x01`, default) | 1,026,000 |
| + Ring perception (`0x03`) † | 733,000 |
| Full (`0x07`) † | 700,000 |

Tox21 passes take only ~6–11 ms, so these timings are noisier than the ChEMBL ones; they exist for the comparison with other toolkits below, which was measured on the same dataset.

## Comparison: libsml vs Industry Standards

Tox21, single thread, in-memory SMILES, same machine. RDKit 2025.09.3 (`Chem.MolFromSmiles`), OpenBabel 3.1.0 (`pybel.readstring`).

| Comparison | libsml | Reference | Gain |
|------------|--------|-----------|------|
| Syntactic parse vs RDKit `sanitize=False` | 1.350M mol/s | 69,694 | **~19×** |
| Default (valence) vs RDKit `sanitize=False` | 1.026M mol/s | 69,694 | **~15×** |
| Full pipeline vs RDKit `sanitize=True` † | 0.700M mol/s | 11,775 | **~59×** |
| Full pipeline vs OpenBabel `readstring` † | 0.700M mol/s | 31,473 | **~22×** |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

Each comparison pairs equivalent work (parse with parse, full perception with full perception); none mixes datasets or thread counts.

## Hardware counters

Both toolkits parse the same first 100,000 ChEMBL molecules, single process, `perf stat -r 3` (libsml at the full `0x07` level, RDKit `MolFromSmiles`):

| Counter | libsml | RDKit |
|---------|--------|-------|
| Cache-miss rate (misses ÷ references) | **4.32%** | 20.41% |
| IPC (instructions per cycle) | **1.90** | 1.58 |

The cache-miss rate (~4.7× lower) and IPC (~20% higher) are work-normalized and are the evidence for the memory-locality benefit of the contiguous CSR / Structure-of-Arrays layout. The raw instruction-count gap is not used as evidence, because RDKit does more work per molecule (full sanitization, stereo perception).

## Memory Usage

Peak RSS while holding every graph of the first 100,000 ChEMBL molecules alive (~29 heavy atoms per molecule on average):

| Toolkit | bytes/molecule |
|---------|----------------|
| **libsml** | **~1,870** |
| OpenBabel (`OBMol`) | ~14,063 (~7.5× libsml) |
| RDKit (`Mol`) | ~23,298 (~12.5× libsml) |

libsml's figure (~64 B per heavy atom) includes per-molecule malloc overhead for the CSR arrays.

## Open goals

- Re-measure the ring perception and full validation levels (`0x03`, `0x07`) on an idle machine after the ring perception rewrite.
- Validate throughput and memory behavior at billion-molecule scale (ZINC20, Enamine REAL).
