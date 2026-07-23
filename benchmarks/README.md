# libsml Benchmarks

Performance benchmarks for the libsml SMILES parser library.

## Directory Structure

```
benchmarks/
├── src/                    # Benchmark programs (C)
│   ├── benchmark_tox21.c
│   ├── benchmark_canonicalization.c
│   └── benchmark_stereochemistry.c
├── datasets/               # Test datasets (CSV)
│   ├── tox21_smiles.csv
│   └── tox21_stereochemistry.csv
├── tools/                  # Automation scripts
│   └── benchmark.py        # Python pipeline
└── README.md              # This file
```

## Available Benchmarks

### 1. Tox21 Benchmark
**Source**: `src/benchmark_tox21.c`  
**Dataset**: `datasets/tox21_smiles.csv` (7,831 molecules)  
**Measures**: Parsing throughput and latency on real-world toxicology data

**Metrics**:
- Throughput: molecules/second
- Average latency: microseconds/molecule
- Success rate: percentage of successfully parsed molecules

**Expected Performance**: ~1.33M mol/s syntactic parse (single-thread, Tox21), ~19–63× faster than RDKit depending on validation level. See [`CANONICAL_RESULTS.md`](CANONICAL_RESULTS.md).

### 2. Canonicalization Benchmark
**Source**: `src/benchmark_canonicalization.c`  
**Dataset**: `datasets/tox21_smiles.csv`  
**Measures**: SMILES canonicalization performance

**Metrics**:
- Canonicalization throughput
- Average latency per molecule
- Success rate

### 3. Stereochemistry Benchmark
**Source**: `src/benchmark_stereochemistry.c`  
**Dataset**: `datasets/tox21_stereochemistry.csv` (972 molecules with @/@@ centers)  
**Measures**: Stereochemistry handling performance

**Metrics**:
- Parsing throughput with stereochemistry
- Latency overhead compared to non-stereo parsing
- Success rate for complex stereochemical structures

## Running Benchmarks

### Compile Benchmarks
```bash
# Compile all benchmarks
make benchmarks

# Or compile individually
gcc -O3 -o benchmarks/src/benchmark_tox21 benchmarks/src/benchmark_tox21.c -Iinclude
gcc -O3 -o benchmarks/src/benchmark_canonicalization benchmarks/src/benchmark_canonicalization.c -Iinclude
gcc -O3 -o benchmarks/src/benchmark_stereochemistry benchmarks/src/benchmark_stereochemistry.c -Iinclude
```

### Run Individual Benchmarks
```bash
# Run from project root
./benchmarks/src/benchmark_tox21
./benchmarks/src/benchmark_canonicalization
./benchmarks/src/benchmark_stereochemistry
```

### Run Python Pipeline (with RDKit comparison)
```bash
# Run from project root
python3 benchmarks/tools/benchmark.py
```

**Requirements**:
- Python 3.7+
- RDKit (for comparison): `pip install rdkit`

**Pipeline Features**:
- Runs all C benchmarks (5 repetitions each)
- Runs RDKit benchmarks (sanitized and unsanitized)
- Computes statistical summary (mean throughput/latency)
- Generates comparison table

## Datasets

### tox21_smiles.csv
- **Source**: Tox21 Challenge Dataset
- **Size**: 7,831 molecules
- **Format**: CSV with SMILES strings (last column)
- **Content**: Real-world toxicology screening data
- **Use**: General parsing performance testing

### tox21_stereochemistry.csv
- **Source**: Filtered from Tox21 dataset
- **Size**: 972 molecules
- **Format**: CSV with SMILES containing @ and @@ stereocenters
- **Content**: Molecules with chiral centers
- **Use**: Stereochemistry handling performance

## Interpreting Results

### Throughput
**Unit**: molecules/second  
**Higher is better**

Typical ranges:
- libsml: 1.2M - 1.5M mol/s
- RDKit (unsanitized): 10K - 15K mol/s
- RDKit (sanitized): 8K - 12K mol/s

### Latency
**Unit**: microseconds/molecule  
**Lower is better**

Typical ranges:
- libsml: 0.7 - 1.0 μs/mol
- RDKit (unsanitized): 70 - 100 μs/mol
- RDKit (sanitized): 80 - 120 μs/mol

### Success Rate
**Unit**: percentage  
**Higher is better**

Expected values:
- libsml Tox21: ~99.5%
- RDKit sanitized: ~95%
- RDKit unsanitized: ~98%

## Performance Goals

- **Target throughput**: 1.0M+ molecules/second
- **Target latency**: <1.0 μs/molecule
- **Target success rate**: >99% on Tox21 dataset

## Adding New Benchmarks

1. Create C program in `src/`:
```c
#include "include/smiles.h"
#include <stdio.h>
#include <time.h>

int main(void) {
    // Load dataset
    // Parse molecules
    // Measure time
    // Print metrics
    return 0;
}
```

2. Add dataset to `datasets/` (if needed)

3. Update `tools/benchmark.py`:
```python
LIBSML_BENCHMARKS = {
    "new_benchmark": "benchmarks/src/benchmark_new",
    # ...
}
```

4. Update Makefile:
```make
benchmarks: benchmark_new
benchmark_new:
    $(CC) $(CFLAGS) -o benchmarks/src/benchmark_new benchmarks/src/benchmark_new.c $(INCLUDES)
```

## Future Benchmarks

Planned additions:
- **benchmark_valence.c**: Measure valence validation overhead
- **benchmark_memory.c**: Memory usage profiling (arena allocator efficiency)
- **benchmark_large_molecules.c**: Scalability testing (proteins, polymers)
- **benchmark_ring_perception.c**: SSSR algorithm performance (when implemented)
- **benchmark_aromaticity.c**: Aromaticity detection performance (when implemented)

## Optimization Flags

Current compilation:
```bash
gcc -O3 -march=native -DNDEBUG
```

Recommended flags:
- `-O3`: Maximum optimization
- `-march=native`: CPU-specific optimizations
- `-DNDEBUG`: Disable assertions
- `-flto`: Link-time optimization (optional)

## References

- **Tox21 Dataset**: [tox21.gov](https://tripod.nih.gov/tox21/challenge/)
- **RDKit**: [rdkit.org](https://www.rdkit.org/)
- **SMILES Specification**: Weininger, D. (1988), JCICS 28:31-36
