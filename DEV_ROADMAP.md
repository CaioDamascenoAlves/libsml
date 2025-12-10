# Development Roadmap - Pragmático

**Objetivo**: Aumentar coverage de 70.9% → 90%+ no ChEMBL
**Status**: Em desenvolvimento ativo
**Última atualização**: 10 dez 2025

---

##  Problema Identificado

**29.1% de falhas no ChEMBL** (2,908 moléculas de 10k)
- RDKit parseia **100%** dessas moléculas
- **Problema está no nosso parser**, não na química

### Causas Principais (dados reais):
1. **Estereoquímica complexa** - 18.3% (10+ centros quirais)
2. **Muitos anéis** - 11.3% (média 14 anéis)
3. **Elementos raros** - 6.1% (Boro principalmente)
4. **Cargas múltiplas** - 2.9%
5. **Cadeias longas** - 2.8% (peptídeos)

---

## Sprint 1: Debug Parser (HIGH PRIORITY)

**Objetivo**: Descobrir POR QUE falhamos onde RDKit passa

### Tarefas:
- [ ] Criar script de debug detalhado
  - Pega 100 falhas aleatórias
  - Testa cada uma no parser com logging detalhado
  - Identifica exatamente ONDE o parser quebra
  - Classifica por tipo de erro (tokenizer vs parser vs validator)

- [ ] Adicionar error reporting melhor
  - Parser deve retornar código de erro específico
  - Posição exata do caractere que causou falha
  - Stack trace interno (debug mode)

- [ ] Fix quick wins
  - Bugs óbvios identificados no debug
  - Casos edge simples

**Entrega**: Lista de bugs específicos + 10+ fixes rápidos
**Impacto esperado**: +5-10% coverage

---

## Sprint 2: Elementos Raros (178 moléculas)

**Objetivo**: Suportar B, Si, Se (cobre 6.1% das falhas)

### Tarefas:
- [ ] Adicionar Boro (B) ao tokenizer
  - 159 moléculas (5.5% das falhas)
  - Casos: organoboranos, ácidos borônicos
  - Valência: 3 (tipicamente)

- [ ] Adicionar Silício (Si)
  - 16 moléculas (0.6%)
  - Casos: silanos, siloxanos
  - Valência: 4

- [ ] Adicionar Selênio (Se)
  - 3 moléculas (0.1%)
  - Valência: 2, 4, 6

- [ ] Testes unitários
  - 10+ moléculas com B
  - 5+ moléculas com Si
  - 3+ moléculas com Se

**Entrega**: B, Si, Se funcionando + testes
**Impacto esperado**: +6% coverage (71% → 77%)

---

## Sprint 3: Estereoquímica Complexa (532 moléculas)

**Objetivo**: Suportar múltiplos centros quirais

### Problema Atual:
- Parser falha com 10+ centros @/@@
- Provavelmente overflow em buffers ou lógica quebrada

### Tarefas:
- [ ] Investigar limite atual de centros quirais
  - Teste com 1, 2, 5, 10, 20 centros
  - Identificar onde quebra

- [ ] Fix buffer overflows (se houver)
  - Stereo arrays podem ser estáticos e pequenos
  - Aumentar ou tornar dinâmicos

- [ ] Melhorar parser de @ / @@
  - Suportar sequências longas sem perder contexto
  - Validar que @ está em contexto válido (não texto)

- [ ] Testes
  - Peptídeos complexos (muitos centros)
  - Antibióticos naturais
  - Casos extremos (20+ centros)

**Entrega**: Múltiplos centros quirais funcionando
**Impacto esperado**: +18% coverage (77% → 95%)

---

## Sprint 4: Muitos Anéis (328 moléculas)

**Objetivo**: Suportar 10+ anéis (média 14)

### Problema Provável:
- Array estático de anéis cheio
- SSSR algorithm complexity exploding
- Timeout em moléculas grandes

### Tarefas:
- [ ] Verificar limites atuais
  - MAX_RINGS definido?
  - Testar com 5, 10, 20, 30 anéis

- [ ] Tornar arrays dinâmicos se necessário
  - Realloc conforme precisar
  - Ou aumentar limite estático (pragmático)

- [ ] Otimizar SSSR para moléculas grandes
  - Early exit se > N anéis
  - Heurísticas para skip fullerenos/complexos

- [ ] Testes
  - Fullerenos (C60, C70)
  - Macrociclos
  - Sistemas fundidos grandes

**Entrega**: 20+ anéis funcionando
**Impacto esperado**: +11% coverage (se após Sprint 3)

---

## Sprint 5: Cargas & Peptídeos (167 moléculas)

**Objetivo**: Cadeias longas + cargas múltiplas

### Tarefas:
- [ ] Suportar cargas múltiplas (++, ---, etc.)
  - Parser aceita [Na+], [Ca++], [Fe+++]
  - Valência ajustada corretamente

- [ ] Otimizar parsing de peptídeos longos
  - >500 caracteres de SMILES
  - Não explodir memória
  - Performance OK (não degradar)

- [ ] Testes
  - Peptídeos (10+ aminoácidos)
  - Sais complexos
  - Casos patológicos (1000+ chars)

**Entrega**: Cargas múltiplas + peptídeos longos
**Impacto esperado**: +5% coverage

---

## Testes E2E

### Objetivo: Garantir qualidade em produção

### Suites:
- [ ] **E2E Parsing**: 1000 moléculas ChEMBL aleatórias
  - Deve parsear >95%
  - Performance >500 mol/s
  - Zero crashes/leaks

- [ ] **E2E Properties**: 100 moléculas com RDKit baseline
  - TPSA: r² >0.93
  - MW: r² >0.95
  - LogP: r² >0.50

- [ ] **E2E Stress**: Edge cases extremos
  - Moléculas gigantes (1000+ átomos)
  - Anéis complexos (fullerenos)
  - Estereoquímica intensa (20+ centros)
  - Elementos raros (todos)

- [ ] **E2E Regression**: Testes de regressão
  - 238 testes unitários existentes devem passar
  - Performance não degrada >10%
  - Nenhuma quebra de API

### CI/CD:
- [ ] GitHub Actions
  - Build em GCC/Clang
  - Testes automatizados
  - Valgrind no CI
  - Benchmark regression

---

## Performance Optimization (após coverage)

### Objetivo: Manter/melhorar performance com features novas

### Áreas:
- [ ] **SIMD Vectorization**
  - LogP calculation (atom counting)
  - TPSA loops
  - Graph traversals
  - Target: +50-100% speedup

- [ ] **Multithreading** (OpenMP)
  - Batch processing de moléculas
  - Paralelizar cálculos independentes
  - Target: N× speedup (N cores)

- [ ] **Memory Pool**
  - Arena allocator para graphs
  - Reuse memory em batch
  - Target: -30% memory, +20% speed

- [ ] **Cache Optimization**
  - Profile com perf/vtune
  - Fix cache misses em hot loops
  - Reorder struct fields

---

## Validação Científica (melhorar r²)

### LogP: r²=0.56 → r²=0.75

**Problema**: Apenas 5 tipos atômicos, 68 no original

#### Tarefas:
- [ ] Expandir fragment table
  - 20 tipos em vez de 5
  - C aromático vs alifático
  - N/O em contextos diferentes
  - Halógenos (F, Cl, Br, I)

- [ ] Re-otimizar com dataset maior
  - 100+ moléculas em vez de 26
  - Scipy regression
  - Validar com ChEMBL

**Target**: r²=0.75 (competitivo com literatura)

### TPSA: r²=0.95 → r²=0.97

**Problema**: Faltam fragmentos raros

#### Tarefas:
- [ ] Adicionar fragmentos faltando
  - 79 fragmentos originais vs ~20 implementados
  - Foco em heteroátomos (S, P)
  - Grupos funcionais complexos

- [ ] Testar em ChEMBL 100k
  - Validar robustez
  - Identificar outliers

**Target**: r²=0.97 (state-of-the-art)

---

## Milestones & Coverage Targets

| Milestone | Coverage | Tarefas | ETA |
|-----------|----------|---------|-----|
| **Baseline** | 70.9% | - | OK Done |
| **Sprint 1** | 75-80% | Debug + quick fixes | 1 semana |
| **Sprint 2** | 77-82% | Elementos raros (B, Si, Se) | 3 dias |
| **Sprint 3** | 90-95% | Estereoquímica complexa | 1 semana |
| **Sprint 4** | 95-97% | Muitos anéis | 4 dias |
| **Sprint 5** | 97-98% | Cargas & peptídeos | 3 dias |
| **E2E Tests** | - | Suite completa | 1 semana |
| **Optimization** | - | SIMD/OpenMP | 2 semanas |
| **Validation** | - | Melhorar r² | 1 semana |

**Total estimado**: 6-8 semanas de desenvolvimento

---

## Priorização (what to do NOW)

### Esta semana:
1. OK Análise de falhas (DONE)
2. **Script de debug detalhado** (hoje)
3. **Implementar Boro** (amanhã)
4. **Fix 10 bugs quick wins** (resto da semana)

### Próxima semana:
5. **Estereoquímica complexa** (prioridade #1)
6. **Muitos anéis** (prioridade #2)
7. **Testes E2E básicos**

### Mês seguinte:
8. Performance optimization (SIMD)
9. Validação científica (LogP)
10. CI/CD completo

---

## Tracking

### Métricas (atualizar semanalmente):
- **Coverage ChEMBL**: 70.9% (baseline)
- **Performance Parsing**: 1.358M mol/s
- **Performance Properties**: 1,050 mol/s
- **TPSA r²**: 0.9455
- **MW r²**: 0.9734
- **LogP r²**: 0.5558
- **Testes**: 238/238 (100%)

### Issues abertas:
- #1: Parser falha em estereoquímica complexa (10+ centros)
- #2: Boro não suportado (159 moléculas)
- #3: Arrays de anéis estouram (14+ anéis)
- #4: Performance degrada com moléculas >500 chars
- #5: LogP r² baixo (0.56) - expandir fragments

---

**Foco**: Coverage primeiro, performance depois.
**Mantra**: "Make it work, make it right, make it fast" - Kent Beck
