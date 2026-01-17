# VME Performance To-Do List

## Current Status (2026-01-17)

### Parsers
- **Legacy Wrapper (smiles.h)**: 1.47 M mol/s
- **SWAR Connectivity (v1)**: 7.79 M mol/s (Opção B implementation)

### Targets
- **Sprint 2 Target**: >15 M mol/s
- **Ultimate Goal**: 100 M mol/s

## Optimization Backlog

1. **Vectorized Token Scanning**
   - Use `_mm256_movemask_epi8` to find atoms and special chars.
   - Jump directly to interesting positions instead of iterating `i++`.
   - *Estimated Gain*: 2-3x

2. **Single-Pass CSR Construction**
   - Eliminate intermediate `LocalEdge` buffer.
   - Needs parallel degree counting or speculative execution.
   - *Estimated Gain*: 1.5x

3. **Prefetching**
   - Prefetch next cache line of SMILES string.
   - *Estimated Gain*: 10-20%

4. **Huge Pages**
   - Use Transparent Huge Pages (THP) for large molecule batches.
   - Reduce TLB misses.
   - *Estimated Gain*: 5-10% (on large datasets)
