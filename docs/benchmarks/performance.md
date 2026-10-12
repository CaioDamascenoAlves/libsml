# Performance Benchmarks

> **SWAR tokenization**: ~17.6M mol/s · **Parse → CSR graph**: up to 5.0M mol/s (12 threads)
> **Hardware**: AMD Ryzen 5 5500U APU (Zen 3) · **Dataset**: ChEMBL Full (2.85M molecules)
> Reproducible numbers: [`benchmarks/CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)

## Parsing Throughput

libsml combines AVX2 vectorization, zero-copy memory mapping and multi-threading. Two distinct numbers must not be conflated: the **SWAR tokenizer** reaches ~17.6M mol/s (atom/boundary tokenization only — no graph, no chemical validation), while **full parsing into a CSR molecular graph** reaches up to **5.0M mol/s on 12 threads** (0.83M single-thread). The ChEMBL database (2.85M) is tokenized in ~0.16 s and fully parsed to CSR in ~0.57 s (12 threads).

## Throughput by stage (ChEMBL 2.85M, 100% parse success)

| Stage | 1 thread | 12 threads |
|-------|----------|------------|
| Parse → CSR graph (syntactic) | 0.83M mol/s | **5.04M mol/s** |
| Parse + valence validation (default) | 0.63M mol/s | 3.77M mol/s |
| Full (+ rings + aromaticity) † | 0.42M mol/s | 2.70M mol/s |
| SWAR tokenization (no graph/validation) | — | ~17.6M mol/s |
| SIMD boundary scan | — | ~106M mol/s |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

## Deep Hardware Exploitation

The secret to these numbers isn't "more hardware," but **better hardware utilization**:

1. **Parallel SIMD Pre-scan**: We scan the input file mapping molecule boundaries at **100 million lines per second** using parallel AVX2 instructions.
2. **SWAR (SIMD Within A Register)**: Instead of reading character-by-character, we load 32 bytes into YMM registers and identify atoms and control tokens using bitmasking.
3. **Unified Memory Zero-Copy**: On APUs like the Ryzen 5500U, the CPU writes directly into GPU-visible memory. The data never hits the main RAM twice.

## Comparison: libsml vs Industry Standards

| Comparison (Tox21, single-thread) | libsml | RDKit 2025.09.3 | Gain |
|-----------------------------------|--------|-----------------|------|
| Syntactic parse | 1.350M mol/s | 69,694 (`sanitize=False`) | **~19×** |
| Full validated pipeline † | 0.700M mol/s | 11,775 (`sanitize=True`) | **~59×** |

† Provisional: measured with the previous ring perception, which did not compute a true SSSR. Pending re-measurement after the ring perception fix.

## Profiling the Limits

At multi-million mol/s (full parse) the bottleneck shifts from CPU logic to **L3 cache bandwidth**, memory throughput, and the OS task scheduler.

## Future Goal: 100M mol/s
The roadmap for Q3 2026 targets **100 million molecules per second** by exploring DDR5/PCIe 5.0 and specialized instruction sets like AVX-512 and AMX.