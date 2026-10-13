# GPU Acceleration (VME)

::: warning Experimental, out of scope for v0.1.0
The Vulkan Molecular Engine (VME) lives in `vme/` and is **not part of the header-only library**. It is out of scope for the current release and is kept only as a candidate future backend for GNN inference (see [`ROADMAP.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/ROADMAP.md)). Parsing and descriptor calculation in libsml are CPU-only.
:::

## What VME is

VME is an experimental hybrid CPU+GPU pipeline: the CPU scans the dataset for molecule boundaries with AVX2, a SWAR parser converts SMILES into atom IDs written into GPU-visible buffers, and Vulkan compute shaders calculate LogP, TPSA and molecular weight. Batches are double-buffered so the CPU fills batch N+1 while the GPU processes batch N.

## Measured result: no GPU speedup for descriptors

Measured on an AMD Ryzen 5 5500U with integrated Radeon graphics (RADV RENOIR, Vulkan 1.4), ChEMBL 2.85M ([`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md), section 9):

| Pipeline | Throughput |
|----------|------------|
| CPU descriptors only (LogP + TPSA + MW over pre-parsed graphs, `smiles_properties.h`), 1 thread | 1.434M mol/s |
| CPU descriptors only, 12 threads | 3.645M mol/s |
| VME fused pipeline (CPU SWAR parsing + GPU buffer management + descriptor shaders), 12 threads | 4.09M mol/s |

The fused VME figure is **not** a GPU descriptor rate: it combines CPU parsing, per-batch GPU buffer setup and dispatch, and descriptor computation. The CPU-only descriptor rate already matches the fused pipeline. LogP, TPSA and MW are too cheap per molecule to amortize the transfer to the GPU, so the pipeline is transfer-bound and GPU offload shows **no demonstrated speedup** for these descriptors.

## Related throughput figures

| Stage | Throughput | Notes |
|-------|------------|-------|
| Parse → CSR graph (1 thread) | 0.83M mol/s | `smiles.h`, syntactic level |
| Parse → CSR graph (12 threads) | 5.04M mol/s | `smiles.h`, OpenMP, syntactic level |
| SWAR tokenization (`vme/`) | ~17.6–18.4M mol/s | no graph, no validation; `benchmark_hybrid_full`, 4 OpenMP threads |
| SIMD boundary scan (`vme/`) | ~99–106M mol/s | boundary detection only; same harness |

The SWAR tokenization and boundary scan rows do not build a molecular graph and must not be compared with parse throughput.

## Running the experimental benchmark

```bash
cd benchmarks/src && make benchmark_hybrid_full
./benchmark_hybrid_full ../datasets/chembl/chembl_smiles_only.txt   # default batch: 16,384 molecules
```

## Future: GNN inference

The candidate use for a Vulkan backend is the paused GNN work (1.58-bit ternary weights): dense matrix multiplication for message passing is compute-bound and may benefit from the GPU, unlike scalar descriptors. No GNN result is claimed here; see [`ROADMAP.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/ROADMAP.md).
