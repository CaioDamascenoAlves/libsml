# Linux Setup Instructions

## Downloading Datasets

The datasets are not included in the repository due to size. Download them:

```bash
# Tox21 dataset (7831 molecules, ~280KB)
cd tests/datasets
wget https://deepchemdata.s3-us-west-1.amazonaws.com/datasets/tox21.csv.gz
gunzip tox21.csv.gz
mv tox21.csv tox21_smiles.csv

# Or use the archived version:
# https://zenodo.org/record/3540423
```

## Building and Testing

```bash
# Compile tests with optimizations
gcc -std=c99 -O3 -march=native -o tests/test_main tests/test_main.c
./tests/test_main

# Run Tox21 benchmark
gcc -std=c99 -O3 -march=native -o tests/benchmark_tox21 tests/benchmark_tox21.c
./tests/benchmark_tox21

# Run canonicalization benchmark
gcc -std=c99 -O3 -march=native -o tests/benchmark_canonicalization tests/benchmark_canonicalization.c
./tests/benchmark_canonicalization
```

## Performance Optimization Flags (Linux)

For maximum performance on Linux:

```bash
# Base optimizations
gcc -std=c99 -O3 -march=native -mtune=native \
    -ftree-vectorize -ffast-math -funroll-loops \
    -flto -o tests/benchmark_tox21 tests/benchmark_tox21.c

# With profile-guided optimization (2-pass build)
# First pass: collect profile data
gcc -std=c99 -O3 -march=native -fprofile-generate \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c
./tests/benchmark_tox21  # Run to collect profile

# Second pass: use profile data
gcc -std=c99 -O3 -march=native -fprofile-use \
    -ftree-vectorize -ffast-math -funroll-loops \
    -o tests/benchmark_tox21 tests/benchmark_tox21.c
```

## Precise Benchmarking on Linux

Linux has better timing precision than Windows. Use `clock_gettime()`:

```c
#include <time.h>

struct timespec start, end;
clock_gettime(CLOCK_MONOTONIC, &start);
// ... benchmark code ...
clock_gettime(CLOCK_MONOTONIC, &end);

double elapsed = (end.tv_sec - start.tv_sec) +
                 (end.tv_nsec - start.tv_nsec) / 1e9;
```

## CPU Governor Settings

For consistent benchmarks, disable CPU frequency scaling:

```bash
# Check current governor
cat /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor

# Set to performance mode (requires root)
sudo cpupower frequency-set -g performance

# Restore after benchmarking
sudo cpupower frequency-set -g powersave
```

## Current Performance Status

**Windows Results (high variance ±30%):**
- Peak measured: 602k mol/s (2.9× vs baseline)
- Target: 1M mol/s
- Gap: 1.66×

**Optimizations Implemented:**
- ✅ Lookup tables for O(1) character classification
- ✅ Arena allocation (single malloc per graph)
- ✅ Morgan ping-pong buffers (6× fewer allocations)
- ✅ Compiler flags: -O3 -march=native

**Next Steps on Linux:**
1. Run stable benchmarks with precise timing
2. Try additional compiler flags (-ftree-vectorize, -ffast-math, -flto)
3. Profile with `perf` to identify remaining bottlenecks
4. Implement SIMD if needed to reach 1M mol/s

## Profiling Tools

```bash
# Install perf
sudo apt-get install linux-tools-generic

# Profile with perf
perf record -g ./tests/benchmark_tox21
perf report

# Cache analysis with cachegrind
valgrind --tool=cachegrind ./tests/benchmark_tox21
cg_annotate cachegrind.out.<pid>

# Memory profiling
valgrind --tool=memcheck --leak-check=full ./tests/test_main
```

## Expected Results on Linux

With better timing precision and CPU control, we expect:
- More stable measurements (variance <5%)
- Potentially higher peak performance (no Windows overhead)
- Ability to reach 1M mol/s target with final optimizations
