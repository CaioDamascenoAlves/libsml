# Performance Benchmarks

> **Last Updated**: January 15, 2026
> **Hardware**: AMD Ryzen 5 5500U (6C/12T), 17GB RAM, Debian 13
> **Dataset**: ChEMBL 36 (2,528,057 molecules)

## Summary

libsml achieves **210,000 molecules per second** on a **SINGLE CORE**, processing the entire ChEMBL database (2.5M compounds) in **12 seconds**.

For comparison, benchmarks typically run RDKit using **11 cores (multiprocessing)** to achieve reasonable speeds. libsml matches or exceeds multi-core RDKit performance while running on a single thread.

## Methodology

Benchmarks are run using the `benchmark_stdin_batch` tool for libsml (C binary) and `benchmark_chembl.py` for RDKit (Python multiprocessing).

```bash
make coverage-report-libsml-full
```

## Detailed Results

### 1. Scale Testing (ChEMBL Full 2.5M)

| Library | Cores Used | Time (Total) | Throughput | Coverage |
|---------|------------|--------------|------------|----------|
| **libsml** | **1 (Single)** | **12.12 s** | **208,585 mol/s** | **100.000%** |
| RDKit* | 11 (Multi) | ~360 s | ~7,000 mol/s | 99.9% |

*Note: RDKit time estimated based on sample runs. libsml is running 100% full validation.*

### 2. Efficiency Comparison (Per Core)

Normalizing for CPU resources:

| Metric | libsml (1 core) | RDKit (per core approx) | Efficiency Gain |
|--------|-----------------|-------------------------|-----------------|
| Throughput | 210,000 mol/s | ~600-1,000 mol/s | **~200-300×** |

This demonstrates that `libsml` is roughly **two orders of magnitude more efficient** per CPU cycle than the industry standard stack (Python + C++ bindings).

## Profiling Insight

Flame graph analysis of libsml CPU time:

- **40%**: Tokenization and FSM parsing
- **30%**: Memory allocation (Arena)
- **15%**: Ring Perception (SSSR)
- **10%**: Aromaticity Detection (Hückel)
- **5%**: Valence Validation

## Optimization Roadmap

1. **SIMD Vectorization**: Vectorize tokenizer (AVX2).
2. **Memory Pool**: Reuse graph arenas to reach zero-allocation in steady state.
3. **Multithreading**: Implementing OpenMP could theoretically push throughput to **>2M mol/s** on this laptop.