# ROADMAP - libsml Development

> **Última atualização**: 15 de janeiro de 2026
> **Estado**: Phase 3 (Scale/HPC) EM ANDAMENTO 🚀
> **Coverage**: **100.000% ChEMBL Full** (2.85M moléculas)
> **Performance**: 1.14M mol/s (OpenMP / 12 threads)
> **Hardware**: AMD Ryzen 5 5500U, 17GB RAM

---

## 🎯 Meta Atual: GPU Acceleration (Vulkan)

Com a CPU saturada (1.14M mol/s via OpenMP), o próximo salto de ordem de magnitude virá da GPU.

**Motivação Científica**:
1.  **CPU Saturation**: O parsing é CPU-bound e já escalou linearmente com os cores (4.6x speedup).
2.  **Compute Shader**: Cálculos como LogP, TPSA e MW são triviais de paralelizar em milhares de threads de GPU.

---

## 📋 Sprint Backlog (Priorizado)

### Sprint 6: Gerenciamento de Memória (Arena Allocator) ✅
**Objetivo**: Eliminar `malloc`/`free` do loop principal. Preparar terreno para Zero-Copy GPU.

- [x] Criar estrutura `SmilesArena` (bloco contíguo de memória).
- [x] Refatorar `smiles_parse` para aceitar `SmilesArena*` opcional.
- [x] Implementar `smiles_parse_batch` que empilha grafos na arena.
- [x] Benchmark: Comparar `malloc` vs `Arena` (Single Thread).
- **Resultado**: Impacto neutro na CPU (gargalo era parsing), mas arquitetura essencial para Vulkan.

### Sprint 7: Paralelismo (OpenMP) ✅
**Objetivo**: Escalar throughput linearmente com número de cores.

- [x] Configurar OpenMP no Makefile.
- [x] Implementar batch processing paralelo.
- [x] Benchmark: Scaling study (1 vs 12 threads).
- **Resultado**: **1.140.000 mol/s** (2.85M moléculas em 2.5s). Speedup de 4.6x.

### Sprint 8: GPU Compute (Vulkan) 🚧
**Objetivo**: Mover a matemática para a GPU.

- [x] Setup `vme_engine` e validação de drivers.
- [x] Portar algoritmos (LogP, TPSA) para GLSL.
- [x] Implementar Batch Processing na GPU.
- [ ] Implementar pipeline híbrido (CPU Parse -> GPU Compute).
- **Status**: Engine VME funcional e testada (TDD Green). Próximo: Integração.

### Sprint 9: ZINC Database (Big Data)
**Objetivo**: Processar dataset que não cabe na RAM (Stream Processing).

- [ ] Baixar amostra ZINC (10M+).
- [ ] Implementar streaming reader (mmap + processamento em chunks).

---

## 🔮 Futuro: Vulkan Molecular Engine (VME)

Apenas após saturar a CPU, a GPU será utilizada para:
1.  **Massive Parallel Processing**: Se precisarmos >100M mol/s.
2.  **Heavy Compute**: Se implementarmos simulação física ou inferência GNN pesada.
3.  **Zero-Copy Integration**: Usar a estrutura de Arena da Sprint 6 para mapear memória direto na GPU.

---

## ✅ Histórico de Conquistas

| Milestone | Data | Resultado |
|-----------|------|-----------|
| **MVP (Baseline)** | Dez 2025 | 70k mol/s, 70% coverage |
| **ChEMBL 10k** | 15 Jan 2026 | 100% coverage (Boro support) |
| **ChEMBL Full (2.85M)** | 15 Jan 2026 | **100.000% coverage**, 1.14M mol/s (OpenMP) |