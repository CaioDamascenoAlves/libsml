# TODO - libsml

> **Status atual**: **100.000% ChEMBL FULL Coverage** (2,528,057/2,528,057) ✅
> **Performance**: 210k mol/s (Single Thread)
> **Próximo Foco**: Otimização de Memória (Arena) e Paralelismo (OpenMP)

---

## Phase 3: High Performance Computing (CPU)

### P0: Memory Arena (Zero Malloc) 🔄
Eliminar o overhead de alocação dinâmica por molécula.
- [ ] Definir `struct SmilesArena`.
- [ ] Implementar `smiles_arena_init`, `smiles_arena_reset`.
- [ ] Criar versão `smiles_parse_into_arena`.
- [ ] Benchmark comparativo.

### P1: Multithreading (OpenMP)
Usar os 12 cores do Ryzen 5500U.
- [ ] Adicionar flag `-fopenmp`.
- [ ] Paralelizar loop de batch com Arenas thread-local.
- [ ] Meta: 2.5M moléculas em < 2 segundos.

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