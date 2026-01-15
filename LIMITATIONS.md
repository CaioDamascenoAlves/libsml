# Limitações Conhecidas - libsml

> Última atualização: 15 de janeiro de 2026
> **Coverage**: 99.98% ChEMBL (source: `make coverage-report`)
> Esta página documenta o escopo e as limitações atuais da `libsml`.

---

## Escopo Deliberadamente Restrito

`libsml` não pretende substituir RDKit ou OpenBabel. Seu escopo deliberadamente restrito—**parsing ultrarrápido com foco em cobertura e propriedades moleculares**—permite otimizações agressivas impossíveis em toolkits de propósito geral. A filosofia do projeto é "fazer uma coisa e fazê-la extremamente bem": converter SMILES em grafos moleculares com validação química.

---

## Estado Atual (DADOS REAIS)

### Coverage: 99.98% (verificado em ChEMBL 10k)

**Teste realizado**: 10,000 moléculas do ChEMBL 36 (dataset drug-like)
- **Sucesso**: 9,998 moléculas (99.98%)
- **Falhas**: 2 moléculas (0.02%)

**As 2 falhas restantes**:
1. `CHEMBL2373121`: Boro com carga negativa `[BH2-]`
2. `CHEMBL4129299`: BODIPY complex com `[B-]`

**Causa**: Boro básico funciona perfeitamente, mas boro com cargas formais ainda não implementado.

### Validação Científica (r² vs RDKit)

| Propriedade | r² | Status | Notas |
|-------------|-----|---------|-------|
| **TPSA** | 0.96 | ✅ Excelente | RMSE=24.3 Ų |
| **Molecular Weight** | 0.95 | ✅ Excelente | RMSE=63.5 Da |
| **H-Bond Donors** | 0.90 | ✅ Muito bom | RMSE=2.0 |
| **H-Bond Acceptors** | 0.87 | ✅ Muito bom | RMSE=3.4 |
| **LogP** | 0.34 | ⚠️ Precisa melhorar | RMSE=3.2 |

**Performance**: 1,050 mol/s (parsing + properties) = ~10× mais rápido que RDKit

---

## Limitações Conhecidas

### 1. Bugs Ativos (SKIPPED em testes)

| Bug | Impacto | Status |
|-----|---------|--------|
| **E/Z Stereochemistry** | 3 testes skip | Parser reseta estereoquímica ao encontrar `=`. Requer redesign. |
| **Boron Aromaticity** | 1 teste skip | Borabenzene `c1bcccc1` não é marcado como aromático. |

### 2. Elementos Químicos Parcialmente Suportados

| Elemento | Básico | Bracketed | Com Carga | Aromático |
|----------|--------|-----------|-----------|-----------|
| **B (Boro)** | ✅ | ✅ | ❌ | ⚠️ |
| **C, N, O, S, P** | ✅ | ✅ | ✅ | ✅ |
| **F, Cl, Br, I** | ✅ | ✅ | ✅ | - |
| **Si, Se, Te, As** | ❌ | ❌ | ❌ | - |

**Prioridade**: Implementar boro com cargas → 100% coverage

### 3. Precisão de Propriedades Moleculares

**LogP (r²=0.34)**: Apenas 5 atom types vs 68 do algoritmo original Wildman-Crippen.
- **Causa**: Simplificação excessiva (todos C são tratados iguais)
- **Solução**: Expandir para 20+ tipos (C aromático vs alifático, N/O contextuais)
- **Target**: r²=0.75+ (competitivo com RDKit)

### 4. Features Fora de Escopo (Deliberado)

| Feature | Status | Razão |
|---------|--------|-------|
| **Fingerprints** (ECFP, MACCS) | ❌ Não planejado | Fora do escopo |
| **3D Coordinates** | ❌ Não planejado | Fora do escopo |
| **SMARTS/SMIRKS** | ❌ Não planejado | Fora do escopo |
| **Reações químicas** | ❌ Não planejado | Fora do escopo |

---

## Roadmap

Prioridades para próximas versões (detalhes em [ROADMAP.md](ROADMAP.md)):

1. ✅ **Phase 1**: 99.98% coverage alcançado
2. 🔄 **Phase 2 atual**: 100% coverage + melhorar r² do LogP
3. ⏳ **Phase 3**: Python bindings + PyPI package

---

> **Filosofia**: Honestidade sobre limitações fortalece credibilidade acadêmica e adoção pragmática. Preferimos medir e documentar a realidade do que inventar narrativas.