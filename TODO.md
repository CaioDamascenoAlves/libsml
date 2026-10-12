# TODO - libsml

> **Status atual**: **WORLD RECORD PERFORMANCE** 🚀
> **Throughput**: parse→CSR até 5.3M mol/s (12 threads); tokenização SWAR 17.6M mol/s ✅ (ver `benchmarks/CANONICAL_RESULTS.md`)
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

  - [x] **SWAR Tokenization**: 17.28M mol/s atingidos via AVX2.
  - [x] **Parallel IO Scan**: Fim do gargalo de leitura (100M mol/s scan).
  - [x] **API de Multi-Propriedades**: Expor LogP/TPSA/MW em despacho único (3.32M mol/s).

## Phase 4: Intelligence & Scale (IN PROGRESS) 🚧

> **Plano Detalhado**: Ver `design/plans/2026-01-20-gnn-bitnet-implementation.md` (9 semanas, 5 sprints)
> **Início Previsto**: 2026-01-20
> **Deadline SBC 2026**: Março 2026

### P0: Graph Neural Networks (GNN) - Sprint 1-4 (6 semanas)

**Sprint 1: Connectivity Extraction (1 semana)**
- [x] Integrar smiles.h via wrapper funcional (`vme_parse_with_connectivity`) ✅
- [x] Validar parser em ChEMBL 10K (100% sucesso, 1.47M mol/s) ✅
- [x] Implementar `vme_swar_extract_bonds()` com SIMD classification (7.79M mol/s) ✅
- [ ] Otimizar scanning para atingir 15M mol/s
- [ ] Detecção de `()` e `1-9` via parallel bit-scanning
- [ ] Gerar matriz de adjacência comprimida (Bit-Adjacency)
- [ ] Validar em ChEMBL mantendo >15M mol/s
- [ ] **Deliverable**: `vme/src/vme_connectivity.c` + unit tests

**Sprint 2: Message Passing Shader (1 semana)**
- [ ] Criar `vme/shaders/gnn_message_passing.comp` (Vulkan GLSL)
- [ ] Estender `VmeMoleculeMeta` com `bond_offset`
- [ ] Upload de CSR adjacency para GPU
- [ ] Benchmark: <1ms para batch de 10K moléculas
- [ ] **Deliverable**: `vme_gnn.c` + validation script (Python)

**Sprint 3: Ternary MatMul AVX2 (2 semanas)**
- [ ] Implementar **1.58-bit Ternary GNN** (XNOR/Popcount based)
- [ ] Criar `gnn/include/bitnet.h` (API pública)
- [ ] Implementar lookup table para popcount acelerado
- [ ] Vetorização AVX2: `_mm256_popcnt_epi64()`
- [ ] Benchmark: >10M predições por segundo
- [ ] **Deliverable**: `gnn/src/ternary_matmul.c` + benchmarks

**Sprint 4: End-to-End Pipeline (2 semanas)**
- [ ] Treinar GNN ternária em Tox21 (PyTorch + QAT)
- [ ] Exportar pesos para formato C (`gnn/weights/tox21_ternary.h`)
- [ ] Integrar pipeline completo: Parse → Bonds → GPU → Inference
- [ ] Validar AUC-ROC >0.85 (state-of-the-art Tox21)
- [ ] **Deliverable**: `benchmark_gnn_full.c` + accuracy report

### P1: Huge Scale Validation - Sprint 5 (1 semana)
- [ ] Download ZINC20 subset (100M moléculas, ~50GB)
- [ ] Processar datasets de >100M moléculas
- [ ] Monitorar memory footprint (<32GB RAM)
- [ ] Benchmark: **5M predições/segundo** (target)
- [ ] **Deliverable**: Performance report + scalability analysis

### P2: Otimizações Futuras (Post-Sprint 5)
- [ ] **100M mol/s Goal**: Otimizar para memória DDR5 e PCIe 5.0
- [ ] Energy efficiency analysis (Watts/prediction)
- [ ] Python/Rust bindings para GNN inference

---

## Concluído (Phase 1 & 2) ✅

- **Parsing**: 100% ChEMBL coverage.
- **Algoritmos**: SSSR, Aromaticidade, PageRank, Centrality.
- **Infra**: Testes unitários, Benchmarks, Documentação, Hardware Spec.
