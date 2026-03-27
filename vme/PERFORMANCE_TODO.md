# VME Performance To-Do List

## Current Status (2026-03-26)

### Parsers
- **Legacy Wrapper (smiles.h)**: 1.47 M mol/s
- **SWAR Connectivity (v1)**: 7.79 M mol/s (Opcao B implementation)
- **SWAR Connectivity (v2 - Hybrid)**: 6.5 M mol/s single-thread (LUT inline for <=32 chars, SIMD bit-scan for >32 chars)

### Hybrid CPU+GPU (Full Pipeline)
- **Throughput**: 12.6-13.1 M mol/s (ChEMBL 2.85M molecules)
- **Hardware**: Ryzen 5500U APU + Vulkan compute

### Targets
- **Sprint 2 Target**: >15 M mol/s
- **Ultimate Goal**: 100 M mol/s

## Optimization Backlog

1. **Branchless Parsing (Function Pointers)**
   - **Status**: TENTADO E REJEITADO
   - **Resultado**: Regressao de performance (1.58M -> 1.38M mol/s).
   - **Causa**: Overhead de chamadas indiretas > custo de branch prediction do switch.
   - **Decisao**: Manter implementacao `switch` otimizada.

2. **Vectorized Token Scanning (Two-Pass Bit-Scan)**
   - **Status**: IMPLEMENTADO (2026-03-26)
   - Uses `generate_chunk_masks_fused()` with AVX2 to produce atom/struct bitmasks per 32-byte chunk.
   - Pass 2 uses `__builtin_ctz()` to jump to relevant positions.
   - **Resultado**: Regressao para moleculas curtas (overhead de mask generation > iteracao direta).
   - **Decisao**: Hybrid approach -- LUT inline para <=32 chars, bit-scan para >32 chars.
   - **Impacto no pipeline completo**: Negligivel (GPU dispatch domina).

3. **Single-Pass CSR Construction**
   - Eliminate intermediate `LocalEdge` buffer.
   - Needs parallel degree counting or speculative execution.
   - *Estimated Gain*: 1.5x

4. **Prefetching**
   - Prefetch next cache line of SMILES string.
   - *Estimated Gain*: 10-20%

## Current Best Performance
- **Throughput (Single-Thread)**: 6.5 M mol/s (Hybrid Pipeline)
- **Throughput (Hybrid CPU+GPU)**: 13.1 M mol/s
- **Dataset**: ChEMBL Full (2.85M molecules)
- **Success Rate**: 100.00%
