# TODO - libsml

> **Status atual**: **100.00% ChEMBL coverage** (10,000/10,000) ✅
> **Hardware**: AMD Ryzen 5 5500U (6C/12T), 17GB RAM
> **Última atualização**: 15 de janeiro de 2026
> **Source of truth**: `make coverage-report`

---

## Estado Atual do Projeto

### Completado (Phase 1 - MVP) ✅

**Core Parsing** (100% Passing):
- ✅ Tokenização SMILES (elementos orgânicos + Boro, Silício, etc.)
- ✅ Parser com branches `()` e ring closures `%10`
- ✅ Estereoquímica tetraédrica: `@`, `@@`
- ✅ Estereoquímica E/Z (Cis/Trans): `/`, `\` (Fully supported!)
- ✅ Cargas formais e isótopos: `[NH4+]`, `[13C]`, `[BH4-]`
- ✅ CSR graph structure (cache-friendly)
- ✅ Validação de valência química (suporte a Boro aniônico)

**Propriedades Moleculares** (61/61 testes, validado em ChEMBL 10k):
- ⚠️  LogP (Wildman-Crippen): r²=0.34 vs RDKit (precisa melhorar)
- ✅ TPSA (Ertl): r²=0.96 vs RDKit
- ✅ Massa Molecular: r²=0.95 vs RDKit
- ✅ HBD (H-bond donors): r²=0.90 vs RDKit
- ✅ HBA (H-bond acceptors): r²=0.87 vs RDKit
- ✅ Lipinski Rule of Five
- ✅ Hibridização atômica (sp³, sp², sp)

**Algoritmos de Grafos** (10 implementados):
- ✅ Ring perception (SSSR) - 680k mol/s
- ✅ Aromaticity detection (Hückel rule + Boro aromático)
- ✅ PageRank molecular
- ✅ Centrality metrics (degree, betweenness, closeness)
- ✅ Clustering coefficient
- ✅ Community detection (Louvain)
- ✅ Substructure search
- ✅ Entropy metrics (Shannon, Dehmer)

**Infraestrutura**:
- ✅ Zero memory leaks (valgrind clean)
- ✅ Documentação Doxygen (API reference)
- ✅ VitePress docs (guias + i18n: EN, PT-BR, ES)
- ✅ Benchmarks vs RDKit
- ✅ Hardware Spec "Source of Truth" automatizado

**Performance atual** (verificado com `make bench-chembl-10k`):
- ✅ 1,050 mol/s (parsing + properties calculation)
- ✅ 21-123× mais rápido que RDKit (parsing puro)
- ✅ ~0.1s para processar 10,000 moléculas (libsml) vs 1.4s (RDKit)

---

## Próximos Passos (Phase 2)

### P0: Melhorar LogP (r²=0.34 → 0.75+)
**Objetivo**: Precisão científica competitiva
- [ ] Expandir de 5 para 20+ atom types
- [ ] Re-otimizar coeficientes com scipy
- [ ] Validar em ChEMBL 10k

### P1: Otimização Extrema (SIMD/AVX2)
**Objetivo**: Aumentar throughput para >2000 mol/s
- [ ] Vetorizar cálculo de LogP e TPSA
- [ ] Memory pool para alocação de grafos em batch

### P2: Python Bindings
**Objetivo**: Tornar a lib utilizável em notebooks
- [ ] CFFI wrapper
- [ ] PyPI package

---

## Dados de Hardware (Real)
- **CPU:** AMD Ryzen 5 5500U with Radeon Graphics (12 logical cores)
- **RAM:** 17 GiB
- **OS:** Debian GNU/Linux 13 (trixie)