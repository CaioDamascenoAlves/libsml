# TODO - libsml

> **Status atual**: **100.000% ChEMBL FULL Coverage** (2,854,815/2,854,815) ✅
> **Performance**: 1.14M mol/s (Multi-Thread OpenMP) 🚀
> **Próximo Foco**: GPU Acceleration (Vulkan Compute)

---

## Phase 3: High Performance Computing (Hybrid CPU/GPU)

### P0: Memory Arena (Zero Malloc) ✅
Eliminar o overhead de alocação dinâmica por molécula.
- [x] Definir `struct SmilesArena`.
- [x] Implementar `smiles_arena_init`, `smiles_arena_reset`.
- [x] Criar versão `smiles_parse_into_arena`.
- [x] Benchmark comparativo (Conclusão: Impacto neutro em CPU-bound, mas vital para GPU).

### P1: Multithreading (OpenMP) ✅
Usar os 12 cores do Ryzen 5500U.
- [x] Adicionar flag `-fopenmp`.
- [x] Paralelizar loop de batch.
- [x] Benchmark: 2.85M moléculas em 2.5s (~1.14M mol/s).

### P2: GPU Acceleration (Vulkan) 🚧
Mover cálculo de propriedades para a GPU.
- [x] Setup `vme_engine` (Boilerplate, Device Selection, Queues).
- [x] Gerenciamento de Memória (Buffers, Mapping, Staging).
- [x] Portar `logp` para GLSL (Compute Shader batch).
- [x] Engine de Execução (Dispatch, Barriers, Multi-buffer binding).
- [ ] **Integração**: Converter `SmilesGraph` (CPU) para `VmeBuffer` (GPU).
- [ ] Benchmark Híbrido: CPU Parse -> GPU Compute.

### P2: SIMD (AVX2)
Vetorizar o tokenizer.
- [ ] Identificar hot loops com `perf`.
- [ ] Implementar versão AVX2 para scan de strings.

---

## Phase 4: Scientific Validation

- [ ] **LogP Melhorado**: Implementar tabela completa de Wildman-Crippen (r² > 0.8).
- [ ] **ZINC Database**: Validar em escala de Big Data (>10M moléculas).

---

## Concluído (Phase 1 & 2) ✅

- **Parsing**: 100% ChEMBL coverage (Orgânicos, Metais, Hipervalentes, E/Z Stereo).
- **Algoritmos**: SSSR, Aromaticidade (Hückel), PageRank, Centrality.
- **Infra**: Testes unitários, Benchmarks, Documentação, Hardware Spec.