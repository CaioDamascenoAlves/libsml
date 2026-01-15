# TODO - libsml

> **Status atual**: **100.000% ChEMBL FULL Coverage** (2,528,057/2,528,057) ✅
> **Performance**: 2.5M moléculas em 12s (210,000 mol/s) - Single Thread
> **Hardware**: AMD Ryzen 5 5500U, 17GB RAM
> **Última atualização**: 15 de janeiro de 2026
> **Source of truth**: `make coverage-report-libsml-full`

---

## Estado Atual do Projeto

### Completado (Phase 1 & 2) ✅

**Core Parsing (Zero Failures on ChEMBL):**
- ✅ Suporte TOTAL a tabela periódica orgânica e inorgânica (incluindo Te, Se, As, At, metais)
- ✅ Suporte a hipervalência extrema (PF6-, IF7, metais coordenados)
- ✅ Suporte a aromaticidade de heteroátomos e cátions (Te+, O+, Se+)
- ✅ Parser robusto para erros de sintaxe (bracket case-insensitivity corrigido)
- ✅ Estereoquímica E/Z e Tetraédrica

**Propriedades Moleculares:**
- ✅ Validação de valência ajustada para 100% da química real
- ✅ Algoritmos de grafos (PageRank, Centrality, etc)
- ✅ Propriedades básicas (TPSA, MW, LogP preliminar)

---

## Próximos Passos (Phase 3 - Scale & Science)

### P0: Validação Científica Rigorosa (LogP)
Agora que processamos tudo, precisamos calcular certo.
- [ ] Melhorar r² do LogP (alvo > 0.8)
- [ ] Validar TPSA em dataset maior

### P1: ZINC Database (Bilhões de Moléculas)
O próximo desafio de escala.
- [ ] Baixar amostra do ZINC20 (10M ou 100M)
- [ ] Testar limites de memória (CSR vs Pointer)

### P2: Performance Multicore
Usar os 12 núcleos do Ryzen.
- [ ] Implementar OpenMP no loop de batch
- [ ] Meta: 2.5M moléculas em < 2 segundos

---

## Marcos Históricos
- **15 Jan 2026**: 100% ChEMBL 10k (Boro support)
- **15 Jan 2026**: 100% ChEMBL 2.5M Full (Rare elements, Hypervalency, Metals)
