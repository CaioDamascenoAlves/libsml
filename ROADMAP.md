# ROADMAP - libsml Development

> **Última atualização**: 15 de janeiro de 2026
> **Estado**: Phase 1 MVP COMPLETO ✅ | Phase 2 iniciando
> **Coverage**: **99.98% ChEMBL** (9,998/10,000) - source: `make coverage-report`
> **Performance**: 1,050 mol/s (AMD Ryzen 5 5500U, 6C/12T)
> **Hardware**: Laptop TDP 15W — thermal throttling em cargas longas
> **Validação**: r²=0.96 (TPSA), r²=0.95 (MW) vs RDKit

---

## 🎯 Foco Atual: 99.98% → 100% + Melhorar Precisão Científica

### Conquista: 99.98% Coverage! ✅

**Situação atual (DADOS REAIS)**:
- Total testado: 10,000 moléculas ChEMBL 36
- Sucesso: 9,998 (99.98%)
- Falhas: 2 (0.02%)

**As 2 falhas restantes**:
1. CHEMBL2373121: `[BH2-]` - boro com carga negativa
2. CHEMBL4129299: `[B-]` - BODIPY complex

**Causa raiz**: Boro básico funciona, mas boro com cargas ainda não implementado.

### Nova Prioridade: Precisão Científica

Com coverage resolvido, o foco muda para:
1. **100% coverage** - suportar boro com cargas
2. **Melhorar r² do LogP** - 0.34 → 0.75+ (competitivo)
3. **Fix bugs conhecidos** - E/Z stereochemistry, aromaticity do B

---

## 📋 Sprint Backlog (Priorizado)

### Sprint 1: Debug & Quick Fixes (ESTA SEMANA)
**Objetivo**: Entender onde exatamente o parser quebra

- [ ] Criar script de debug detalhado
  - Testar 100 falhas aleatórias
  - Logging detalhado de cada passo (tokenizer/parser/validator)
  - Identificar padrões comuns de erro
  - Classificar por tipo (syntax error, overflow, validation, etc.)

- [ ] Melhorar error reporting
  - Parser retorna código de erro específico
  - Posição exata do caractere problemático
  - Debug mode com stack trace interno

- [ ] Corrigir 10+ bugs quick wins
  - Bugs óbvios identificados
  - Casos edge simples
  - Low-hanging fruit

**Impacto**: +5-10% coverage (71% → 75-80%)
**Tempo**: 3-5 dias

### Sprint 2: Elementos Raros (B, Si, Se)
**Objetivo**: Suportar Boro, Silício, Selênio

- [ ] Implementar Boro (B)
  - Adicionar ao tokenizer (159 moléculas afetadas)
  - Valência: 3 (típica em organoboranos)
  - Casos: ácidos borônicos, pinacol esters
  - Testes: 10+ moléculas

- [ ] Implementar Silício (Si)
  - 16 moléculas afetadas
  - Valência: 4
  - Casos: silanos, siloxanos

- [ ] Implementar Selênio (Se)
  - 3 moléculas afetadas
  - Valências: 2, 4, 6

**Impacto**: +6% coverage (após Sprint 1)
**Tempo**: 2-3 dias

### Sprint 3: Estereoquímica Complexa (PRIORIDADE #1)
**Objetivo**: Suportar 10+ centros quirais

- [ ] Investigar limite atual
  - Testar com 1, 2, 5, 10, 20 centros
  - Identificar exatamente onde quebra

- [ ] Fix buffer/array overflows
  - Stereo arrays provavelmente estáticos
  - Aumentar ou tornar dinâmicos

- [ ] Melhorar parser @/@@
  - Suportar sequências longas
  - Manter contexto corretamente
  - Validar posicionamento

- [ ] Testes complexos
  - Peptídeos (10+ aminoácidos)
  - Antibióticos naturais
  - Casos extremos (20+ centros)

**Impacto**: +18% coverage (maior ganho potencial!)
**Tempo**: 5-7 dias

### Sprint 4: Muitos Anéis
**Objetivo**: Suportar 14+ anéis (média das falhas)

- [ ] Verificar limites atuais
  - MAX_RINGS definido?
  - Testar 5, 10, 20, 30 anéis

- [ ] Fix array limits
  - Realloc dinâmico ou aumentar estático
  - Escolha pragmática

- [ ] Otimizar SSSR para moléculas grandes
  - Early exit se muito complexo
  - Heurísticas para skip casos patológicos

- [ ] Testes
  - Fullerenos (C60, C70)
  - Macrociclos
  - Sistemas fundidos

**Impacto**: +11% coverage
**Tempo**: 3-4 dias

### Sprint 5: Cargas & Peptídeos
**Objetivo**: Cargas múltiplas + cadeias longas

- [ ] Cargas múltiplas
  - [Na+], [Ca++], [Fe+++]
  - Parsing + validação de valência

- [ ] Otimizar peptídeos longos
  - >500 caracteres
  - Não explodir memória
  - Performance OK

- [ ] Testes
  - Peptídeos (10+ aa)
  - Sais complexos
  - Casos patológicos (1000+ chars)

**Impacto**: +5% coverage
**Tempo**: 2-3 dias

---

## 🧪 Testes E2E (após sprints)

### E2E Parsing
- [ ] 1000 moléculas ChEMBL aleatórias
- [ ] Coverage >95%
- [ ] Performance >500 mol/s
- [ ] Zero crashes/leaks (valgrind)

### E2E Properties
- [ ] 100 moléculas vs RDKit
- [ ] TPSA: r² >0.93
- [ ] MW: r² >0.95
- [ ] LogP: r² >0.50

### E2E Stress
- [ ] Moléculas gigantes (1000+ átomos)
- [ ] Fullerenos
- [ ] 20+ centros quirais
- [ ] Todos elementos raros

### E2E Regression
- [ ] 238 testes unitários passam
- [ ] Performance não degrada >10%
- [ ] API não quebra

---

## ⚡ Performance Optimization (depois de 90% coverage)

### SIMD Vectorization
- [ ] LogP calculation (atom counting loops)
- [ ] TPSA loops
- [ ] Graph traversals
- **Target**: +50-100% speedup

### Multithreading (OpenMP)
- [ ] Batch processing paralelo
- [ ] Paralelizar cálculos independentes
- **Target**: N× speedup (N cores)

### Memory Pool
- [ ] Arena allocator
- [ ] Reuse em batch
- **Target**: -30% memory, +20% speed

### Cache Optimization
- [ ] Profile com perf/vtune
- [ ] Fix cache misses
- [ ] Reorder struct fields

---

## 🔬 Validação Científica (melhorar r²)

### LogP: 0.56 → 0.75
**Problema**: Apenas 5 tipos atômicos (original tem 68)

- [ ] Expandir para 20 tipos
  - C aromático vs alifático
  - N/O em contextos diferentes
  - Halógenos individuais (F, Cl, Br, I)

- [ ] Re-otimizar com 100+ moléculas
  - Scipy regression
  - Validar em ChEMBL

**Target**: r²=0.75 (competitivo)

### TPSA: 0.95 → 0.97
**Problema**: 20 fragmentos vs 79 do original

- [ ] Adicionar fragmentos faltando
  - Foco em S, P
  - Grupos funcionais complexos

- [ ] Validar em ChEMBL 100k

**Target**: r²=0.97 (state-of-the-art)

---

## 📦 Infraestrutura

### CI/CD
- [ ] GitHub Actions
  - Build GCC + Clang
  - Testes automatizados
  - Valgrind no CI
  - Benchmark regression detection

### Python Bindings (Phase 3)
- [ ] Pybind11 ou CFFI
- [ ] PyPI package
- [ ] Documentação Sphinx
- [ ] Jupyter notebook examples

### Documentation
- [ ] ✅ Doxygen API (DONE)
- [ ] ✅ VitePress guides (DONE)
- [ ] ✅ Thesis chapter (DONE)
- [ ] ✅ Benchmark comparison (DONE)
- [ ] Tutorial videos (YouTube)

---

## 📊 Milestones & Timeline

| Milestone | Coverage | Status | ETA |
|-----------|----------|--------|-----|
| Baseline | 70.9% | ✅ Done | - |
| Sprint 1 (Debug) | 75-80% | 🔄 In Progress | Esta semana |
| Sprint 2 (Elementos) | 77-82% | ⏳ Pending | +3 dias |
| Sprint 3 (Stereo) | 90-95% | ⏳ Pending | +1 semana |
| Sprint 4 (Anéis) | 95-97% | ⏳ Pending | +4 dias |
| Sprint 5 (Cargas) | 97-98% | ⏳ Pending | +3 dias |
| E2E Tests | - | ⏳ Pending | +1 semana |
| Optimization | - | ⏳ Pending | +2 semanas |
| Validation | - | ⏳ Pending | +1 semana |

**Total estimado**: 6-8 semanas

---

## ✅ Completo (Phase 1)

### Core Features
- ✅ Parsing SMILES (branches, rings, stereo básico)
- ✅ CSR graph structure (data-oriented design)
- ✅ Canonicalização (Morgan algorithm)
- ✅ Ring perception SSSR (680k mol/s)
- ✅ Isótopos e valência
- ✅ Internacionalização (EN, PT-BR, ES)
- ✅ Acessibilidade (screen readers)

### Chemistry Features (59/59 testes)
- ✅ Hibridização Atômica (sp³,sp²,sp) - 10/10
- ✅ CIP Stereochemistry (R/S) - 4/4
- ✅ LogP (Wildman-Crippen) - 13/13
- ✅ TPSA (Ertl algorithm) - 15/15
- ✅ Lipinski Rule of Five - 17/17

### Graph Algorithms (10 implementados)
- ✅ PageRank Molecular
- ✅ Betweenness Centrality
- ✅ Degree & Closeness Centrality
- ✅ Clustering Coefficients
- ✅ Community Detection (Louvain)
- ✅ Shortest Paths (BFS)
- ✅ Shannon Entropy
- ✅ Graph Entropy (Dehmer)
- ✅ Substructure Search
- ✅ Aromaticity Detection

### Validação
- ✅ ChEMBL 7k: r²=0.95 (TPSA), r²=0.97 (MW)
- ✅ 238 testes (21 suites, 100% passing)
- ✅ Zero memory leaks (valgrind clean)

### Documentação
- ✅ Doxygen API (HTML completo)
- ✅ VitePress guides (molecular properties + graph algorithms)
- ✅ Thesis chapter (711 linhas LaTeX)
- ✅ Benchmark comparison vs RDKit (600+ linhas)
- ✅ README atualizado

---

## 🚀 Ações Imediatas (Hoje/Amanhã)

### Hoje:
1. ✅ Análise de falhas (DONE - analyze_failures.py)
2. ✅ DEV_ROADMAP.md criado (DONE)
3. **Criar debug_parser.py** - script detalhado de debugging
4. **Começar Sprint 1** - identificar 10 quick fixes

### Amanhã:
5. **Implementar Boro** (quick win - 5.5% das falhas)
6. **Corrigir 5 bugs** identificados no debug
7. **Testes unitários** para Boro

### Esta semana:
8. **Completar Sprint 1** (debug + fixes)
9. **Começar Sprint 3** (estereoquímica - prioridade)
10. **Setup CI básico** (GitHub Actions)

---

## 📚 Referências para Implementação

### SMILES Specification
- OpenSMILES v1.0: http://opensmiles.org/
- Daylight Theory Manual: https://www.daylight.com/dayhtml/doc/theory/

### Elementos Raros
- Boro: Organoboron chemistry textbook
- Silício: Silanes and siloxanes handbook
- Periodic table: IUPAC valence rules

### Estereoquímica
- CIP Rules: Cahn, Ingold & Prelog (1966)
- Chirality detection: RDKit implementation (reference)

### Performance
- SIMD: Intel Intrinsics Guide
- OpenMP: LLNL OpenMP tutorial
- Cache: "What Every Programmer Should Know About Memory" (Drepper)

---

## 📝 Notes

- **Foco**: Coverage primeiro, depois performance
- **Mantra**: "Make it work, make it right, make it fast"
- **Pragmatismo**: Quick fixes > perfeição
- **Dados**: Sempre medir antes de otimizar

**Ver DEV_ROADMAP.md para detalhes técnicos de cada sprint**
