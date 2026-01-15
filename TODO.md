# TODO - libsml

> **Status atual**: **99.98% ChEMBL coverage** (9,998/10,000) ✅
> **Hardware**: AMD Ryzen 5 5500U (6C/12T) @ 2.1-4.0 GHz, 20GB RAM
> **Última atualização**: 15 de janeiro de 2026
> **Source of truth**: `make coverage-report`

---

## Estado Atual do Projeto

### Completado (Phase 1 - MVP) ✅

**Core Parsing** (testes passando com 4 skips conhecidos):
- ✅ Tokenização SMILES (elementos orgânicos C, N, O, S, P + halogênios + Boro)
- ✅ Parser com branches `()` e ring closures `%10`
- ✅ Estereoquímica básica: `@`, `@@`
- ⚠️  E/Z estereoquímica `/`, `\` (bug conhecido - skip)
- ✅ Cargas formais e isótopos: `[NH4+]`, `[13C]`
- ✅ CSR graph structure (cache-friendly)
- ✅ Validação de valência química

**Propriedades Moleculares** (59/59 testes, validado em ChEMBL 10k):
- ⚠️  LogP (Wildman-Crippen): r²=0.34 vs RDKit (precisa melhorar)
- ✅ TPSA (Ertl): r²=0.96 vs RDKit (excelente!)
- ✅ Massa Molecular: r²=0.95 vs RDKit (excelente!)
- ✅ HBD (H-bond donors): r²=0.90 vs RDKit
- ✅ HBA (H-bond acceptors): r²=0.87 vs RDKit
- ✅ Lipinski Rule of Five
- ✅ Hibridização atômica (sp³, sp², sp)

**Algoritmos de Grafos** (10 implementados):
- ✅ Ring perception (SSSR) - 680k mol/s
- ✅ Aromaticity detection (Hückel rule)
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
- ✅ Thesis chapter (LaTeX)

**Performance atual** (verificado com `make bench-chembl-10k`):
- ✅ 1,050 mol/s (parsing + properties calculation)
- ✅ 21-123× mais rápido que RDKit (parsing puro)
- ✅ ~0.1s para processar 10,000 moléculas (libsml) vs 1.4s (RDKit)

---

## Limitações Conhecidas

### Coverage: 99.98% (2 falhas em 10,000)

**Análise das 2 falhas no ChEMBL 10k** (dados REAIS):
1. **CHEMBL2373121**: Boro com carga negativa `[BH2-]` (borane anion)
2. **CHEMBL4129299**: BODIPY complex `[B-]` com grupos volumosos

**Causa raiz**:
- Boro básico (`B`, `[B]`) funciona ✅
- Boro com cargas (`[B-]`, `[BH2-]`) ainda não suportado ⚠️

### Bugs Conhecidos (SKIPPED em testes)

1. **E/Z Stereochemistry** (3 testes skip):
   - Parsing de `/` e `\` perde informação ao encontrar `=`
   - Requer redesign para armazenar estereoquímica das ligações adjacentes
   - Moléculas como `F/C=C/F` não capturam direção corretamente

2. **Aromaticity Detection do Boro** (1 teste skip):
   - Borabenzene `c1bcccc1` não marca B como aromático
   - Detecção de aromaticidade precisa considerar Boro

### Melhorias de Precisão (não são bugs, apenas oportunidades)

1. **LogP: r²=0.34 → objetivo r²=0.75+**
   - Apenas 5 atom types vs 68 do algoritmo original
   - Expandir para 20+ tipos (C aromático vs alifático, N/O contextuais, etc.)
   - Re-otimizar coeficientes com scipy em dataset maior

**Nota**: Com 99.98% coverage, o foco muda de "parsear mais moléculas" para "melhorar precisão científica das propriedades"

---

## Prioridades

### P0: Boro com Cargas (0.02% → 100%)
**Objetivo**: Parsear as 2 moléculas que faltam

- [ ] Suportar `[BH2-]` (borane anion)
- [ ] Suportar `[B-]` (boro aniônico em BODIPY)
- [ ] Validar valência de boro com cargas

**Impacto**: 99.98% → 100% coverage ✅
**Tempo estimado**: 1 dia

### P1: Fix E/Z Stereochemistry Bug
**Objetivo**: Capturar direcionalidade corretamente

- [ ] Redesenhar parsing de `/` e `\`
- [ ] Armazenar estereoquímica das ligações adjacentes à dupla
- [ ] Testes: `F/C=C/F` (trans), `F/C=C\F` (cis)

**Impacto**: Fix 3 testes skip
**Tempo estimado**: 3-4 dias

### P2: Aromaticity Detection para Boro
**Objetivo**: Detectar borabenzene como aromático

- [ ] Atualizar algoritmo de Hückel para considerar B
- [ ] Teste: `c1bcccc1`

**Impacto**: Fix 1 teste skip
**Tempo estimado**: 1-2 dias

### P3: Melhorar LogP (r²=0.34 → 0.75+)
**Objetivo**: Precisão científica competitiva

- [ ] Expandir de 5 para 20+ atom types
- [ ] Re-otimizar coeficientes com scipy
- [ ] Validar em ChEMBL 10k

**Impacto**: Publicação científica credível
**Tempo estimado**: 1 semana

---

## Otimizações Futuras (Após 95% Coverage)

### Performance (Atual: 1,050 mol/s)

**SIMD Vectorization**:
- [ ] LogP calculation (atom counting loops)
- [ ] TPSA loops
- Target: +50-100% throughput

**Multithreading (OpenMP)**:
- [ ] Batch processing paralelo
- Target: N× speedup (N cores)

**Memory Pool**:
- [ ] Arena allocator para batch
- Target: -30% memory, +20% speed

### Validação Científica

**LogP: 0.56 → 0.75**:
- [ ] Expandir de 5 para 20+ atom types
  - C aromático vs alifático
  - N/O em contextos diferentes
  - Halógenos individuais
- [ ] Re-otimizar com scipy em 100+ moléculas

**TPSA: 0.95 → 0.97**:
- [ ] Adicionar fragmentos faltando (S, P complexos)

---

## Infraestrutura

### CI/CD
- [ ] GitHub Actions
  - Build GCC + Clang
  - Testes automatizados
  - Valgrind
  - Benchmark regression detection

### Python Bindings (Phase 3)
- [ ] Pybind11 ou CFFI
- [ ] PyPI package
- [ ] Jupyter examples

### Documentação
- ✅ Doxygen API (DONE)
- ✅ VitePress guides (DONE)
- ✅ Thesis chapter (DONE)
- [ ] Tutorial videos

---

## Não Planejado (Out of Scope)

- Fingerprints (ECFP, MACCS)
- Estruturas 3D / conformer generation
- SMARTS/SMIRKS (pattern matching)
- Reações químicas
- Docking molecular

**Filosofia**: "Fazer uma coisa e fazê-la extremamente bem"

---

## Dados de Hardware (Contexto)

**Ambiente de desenvolvimento**:
- CPU: AMD Ryzen 5 5500U (6C/12T) @ 2.1-4.0 GHz
- RAM: 20GB DDR4
- Storage: 256GB NVMe SSD
- OS: Ubuntu 24.04 LTS
- Compiler: GCC 13.3.0 (-O3 -march=native)

**Limitações**:
- Laptop TDP 15W (thermal throttling em cargas longas)
- Background processes mínimos
- AC power durante benchmarks

**Implicação**: Performance reportada é conservadora. Hardware dedicado (Ryzen 9, Threadripper, Xeon) deve alcançar 2-5× mais throughput.

---

## Mantra do Projeto

> "Make it work, make it right, make it fast" — Kent Beck

1. **Coverage primeiro** (work): 70% → 95%
2. **Validação científica** (right): r² > 0.9
3. **Performance** (fast): SIMD, OpenMP, memory pools

---

## Referências

- ChEMBL 36: https://www.ebi.ac.uk/chembl/
- OpenSMILES v1.0: http://opensmiles.org/
- RDKit: https://www.rdkit.org/
- Daylight Theory: https://www.daylight.com/dayhtml/doc/theory/
