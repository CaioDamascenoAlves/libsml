# ROADMAP - libsml Development

> **Última atualização**: 15 de janeiro de 2026
> **Estado**: Phase 2 (Validation) COMPLETA ✅ | Phase 3 (Scale) INICIANDO
> **Coverage**: **100.000% ChEMBL Full** (2.5M moléculas)
> **Performance**: 210k mol/s (Single Thread)
> **Hardware**: AMD Ryzen 5 5500U, 17GB RAM

---

## 🎯 Meta Atual: CPU Maxout (2M+ mol/s)

Alinhado com a tese e a revisão bibliográfica, o foco agora é extrair o máximo da arquitetura de CPU moderna antes de introduzir a complexidade de GPU/Vulkan.

**Motivação Científica**:
1.  **Cache Optimization**: Malloc/free para cada molécula fragmenta memória e mata o prefetcher. Solução: **Memory Arenas**.
2.  **Multicore Scaling**: Estamos usando 1/12 da capacidade da CPU. Solução: **OpenMP**.
3.  **SIMD**: Otimização de nível de instrução para tokenização.

---

## 📋 Sprint Backlog (Priorizado)

### Sprint 6: Gerenciamento de Memória (Arena Allocator)
**Objetivo**: Eliminar `malloc`/`free` do loop principal. Preparar terreno para Zero-Copy GPU.

- [ ] Criar estrutura `SmilesArena` (bloco contíguo de memória).
- [ ] Refatorar `smiles_parse` para aceitar `SmilesArena*` opcional.
- [ ] Implementar `smiles_parse_batch` que empilha grafos na arena.
- [ ] Benchmark: Comparar `malloc` vs `Arena` (Single Thread).
- **Target**: +30% performance, redução drástica de cache misses.

### Sprint 7: Paralelismo (OpenMP)
**Objetivo**: Escalar throughput linearmente com número de cores.

- [ ] Configurar OpenMP no Makefile.
- [ ] Implementar batch processing paralelo (cada thread tem sua Arena local).
- [ ] Benchmark: Scaling study (1, 2, 4, 8, 12 threads).
- **Target**: > 2.000.000 mol/s (10x speedup).

### Sprint 8: Validação Científica (LogP v2)
**Objetivo**: Tornar o LogP utilizável cientificamente.

- [ ] Implementar dicionário de 68 atom types (Wildman-Crippen completo).
- [ ] Re-validar contra RDKit (r² > 0.8).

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
| **ChEMBL Full (2.5M)** | 15 Jan 2026 | **100.000% coverage**, 210k mol/s (Te, Se, Hypervalency) |