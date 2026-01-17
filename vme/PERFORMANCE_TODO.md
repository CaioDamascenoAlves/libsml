# VME Performance To-Do List

## Current Status (2026-01-17)

### Parsers
- **Legacy Wrapper (smiles.h)**: 1.47 M mol/s
- **SWAR Connectivity (v1)**: 7.79 M mol/s (Opção B implementation)

### Targets
- **Sprint 2 Target**: >15 M mol/s
- **Ultimate Goal**: 100 M mol/s

## Optimization Backlog

1. **Branchless Parsing (Function Pointers)**
   - **Status**: TENTADO E REJEITADO
   - **Resultado**: Regressão de performance (1.58M -> 1.38M mol/s).
   - **Causa**: Overhead de chamadas indiretas > custo de branch prediction do switch.
   - **Decisão**: Manter implementação `switch` otimizada.

2. **Vectorized Token Scanning (Fused SWAR)**
   - Use `_mm256_movemask_epi8` to find atoms and special chars.
   - Jump directly to interesting positions instead of iterating `i++`.
   - *Estimated Gain*: 2-3x (Target: 3.0M mol/s)

3. **Single-Pass CSR Construction**
   - Eliminate intermediate `LocalEdge` buffer.
   - Needs parallel degree counting or speculative execution.
   - *Estimated Gain*: 1.5x

4. **Prefetching**
   - Prefetch next cache line of SMILES string.
   - *Estimated Gain*: 10-20%

## Current Best Performance
- **Throughput (Single-Thread)**: 1.57 M mol/s (Full Connectivity)
- **Throughput (12 Threads)**: 9.58 M mol/s (OpenMP)
- **Dataset**: ChEMBL Full (2.85M molecules)
- **Success Rate**: 100.00%

