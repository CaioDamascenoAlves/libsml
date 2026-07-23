# GPU Acceleration (VME)

The Vulkan Molecular Engine (VME) is the hardware acceleration core of `libsml`. It enables massive parallelization of molecular property calculations using GPU Compute Shaders.

## Performance Overview

By offloading property calculations to the GPU and using vector instructions (AVX2) on the CPU, `libsml` achieves throughputs that are unattainable by traditional chemoinformatics libraries.

| Stage | Throughput | Implementation |
|-------|------------|----------------|
| Parse → CSR graph (1 thread) | 0.81M mol/s | Single-thread C99 |
| Parse → CSR graph (12 threads) | **5.33M mol/s** | OpenMP multi-core |
| SWAR tokenization | ~17.6M mol/s | AVX2 SWAR (no graph/validation) |
| SIMD boundary scan | ~106M mol/s | Parallel AVX2 pre-scan |

> The GPU (VME) accelerates **molecular-property computation** (LogP/TPSA/MW), not parsing itself. Parsing throughput above is CPU-side. See [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md).

## Architecture: The VME Pipeline

The VME engine follows a hybrid architecture designed for zero-copy data transfer:

1. **Parallel SIMD Scanner**: The CPU scans the dataset in parallel using AVX2, finding molecule boundaries at **100M mol/s**.
2. **SWAR Fused Parser**: A vectorized parser converts SMILES strings directly into GPU-compatible atom IDs in 256-bit chunks.
3. **Double Buffering**: While the GPU computes Batch $N$, the CPU is already parsing Batch $N+1$.
4. **Vulkan Compute**: Dedicated GLSL shaders calculate LogP, TPSA, and MW in a single memory pass (Kernel Fusion).

## Configuration

To achieve maximum performance on hardware like the Ryzen 5500U APU, the engine uses **Unified Memory**. This allows the GPU to access CPU-mapped buffers without PCIe transfer overhead.

### Batch Sizes
The optimal batch size for most GPUs is $2^{14}$ (16,384 molecules). This aligns perfectly with GPU workgroups (64 threads) and wavefronts.

```bash
# Running the ultra-speed benchmark
./benchmark_hybrid_full dataset.txt --batch-size 16384
```

## Future: GNN Inference
The next stage of VME development is the integration of **1.58-bit Graph Neural Networks**. By using ternary weights and bitwise operations, VME will be able to perform toxicity screening on billions of molecules in minutes.
