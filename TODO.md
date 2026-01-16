# TODO - libsml

> **Status atual**: **WORLD RECORD PERFORMANCE** 🚀
> **Throughput**: 17.28M mol/s (VME SWAR-Fused Mode) ✅
> **Dataset**: 100% ChEMBL FULL (2.85M molecules in 0.16s)
> **Próximo Foco**: GNN Inference (1.58-bit) & 100M mol/s goal.

---

## Phase 3: Ultra-High Performance Computing (DONE) ✅

### P0: Memory Arena (Zero Malloc) ✅
- [x] Implementar `SmilesArena` para O(1) cleanup.

### P1: Multithreading (OpenMP) ✅
- [x] Paralelização de batch processing.

### P2: GPU Acceleration (Vulkan) ✅
- [x] VME Engine (Vulkan Molecular Engine) operacional.
- [x] Compute shaders otimizados (LogP, TPSA, MW).

### P3: SIMD Optimization (AVX2/SWAR) ✅
- [x] **SWAR Fused Parser**: Eliminação de objetos intermediários.
- [x] **Parallel SIMD Scanner**: 100M mol/s IO scan speed.
- [x] **Zero-Copy**: mmap direto para registradores YMM e buffer da GPU.

---

## Phase 4: Intelligence & Scale (IN PROGRESS) 🚧

### P0: Graph Neural Networks (GNN)
Inferência de toxicidade e propriedades ADME em tempo real.
- [ ] Implementar **1.58-bit Ternary GNN** (XNOR/Popcount based).
- [ ] Integrar pesos de rede neural em Shaders Vulkan.
- [ ] Benchmark: 10M predições por segundo.

### P1: SIMD Connectivity (Bonds)
Extração completa do grafo sem perda de performance.
- [ ] Implementar detecção de `()` e `1-9` via bit-scanning paralelo.
- [ ] Gerar matriz de adjacência comprimida (Bit-Adjacency).

### P2: Huge Scale Validation
- [ ] **ZINC20/Enamine**: Processar datasets de >1 bilhão de moléculas.
- [ ] **100M mol/s Goal**: Otimizar para memória DDR5 e PCIe 5.0.

---

## Concluído (Phase 1 & 2) ✅

- **Parsing**: 100% ChEMBL coverage.
- **Algoritmos**: SSSR, Aromaticidade, PageRank, Centrality.
- **Infra**: Testes unitários, Benchmarks, Documentação, Hardware Spec.
