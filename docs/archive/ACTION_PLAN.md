# PLANO DE AÇÃO - Química Fundamental

> **Data**: 9 de dezembro de 2025  
> **Objetivo**: Transformar libsml de "parser rápido" para "biblioteca quimioinformática completa"  
> **Prazo**: 3 meses (jan-mar 2026)

---

## 🎯 VISÃO GERAL

### Estado Atual (HONEST ASSESSMENT)
- ✅ Parser SMILES funcional (1.36M mol/s)
- ✅ 10 algoritmos de grafos implementados
- ✅ 179 testes passando
- ❌ **Química fundamental ausente** (LogP, TPSA, validação robusta)
- ❌ **SSSR ingênuo** (66% degradação de performance)
- ❌ **Benchmarks enviesados** (comparação injusta com RDKit)

### Estado Desejado (3 meses)
- ✅ Parser + Validação Química Robusta
- ✅ Propriedades Moleculares (LogP, TPSA, Lipinski)
- ✅ SSSR Otimizado (< 20% degradação)
- ✅ Benchmarks Honestos (comparações justas)
- ✅ Tese com Rigor Científico

---

## 📋 SPRINTS (2 semanas cada)

### **SPRINT 1: Hibridização e Geometria** (15-28 dez 2025)

#### Goals
- [ ] Detectar hibridização de átomos (sp, sp2, sp3)
- [ ] Validar geometria molecular (ângulos, comprimentos)
- [ ] Tensão de anel (cyclopropane vs cyclohexane)

#### Tasks
```c
// APIs a implementar
typedef enum {
    SMILES_HYBRID_SP,
    SMILES_HYBRID_SP2,
    SMILES_HYBRID_SP3,
    SMILES_HYBRID_SP3D,
    SMILES_HYBRID_SP3D2
} SmilesHybridization;

SmilesHybridization smiles_atom_hybridization(const SmilesGraph*, int atom);
bool smiles_validate_geometry(const SmilesGraph*);
float smiles_ring_strain(const SmilesGraph*, int ring_idx);
```

#### Tests (20+ novos testes)
- Methane (sp3), ethene (sp2), ethyne (sp)
- Benzene (sp2 aromatic), pyridine
- Cyclopropane (high strain), cyclohexane (low strain)
- Hypervalent: PCl5 (sp3d), SF6 (sp3d2)

#### Success Criteria
- 20/20 tests passing
- Correlation with RDKit > 90%
- Zero memory leaks

---

### **SPRINT 2: Estereoquímica CIP Completa** (29 dez - 11 jan 2026)

#### Goals
- [ ] Implementar regras Cahn-Ingold-Prelog completas
- [ ] Distinguir (R) vs (S), (E) vs (Z)
- [ ] Detectar meso compounds
- [ ] Enumerar estereoisômeros

#### Tasks
```c
typedef enum {
    SMILES_CIP_R,
    SMILES_CIP_S,
    SMILES_CIP_E,
    SMILES_CIP_Z,
    SMILES_CIP_UNDEFINED
} SmilesCIPLabel;

SmilesCIPLabel smiles_cip_label(const SmilesGraph*, int chiral_center);
bool smiles_is_meso(const SmilesGraph*);
int smiles_enumerate_stereoisomers(const SmilesGraph*, SmilesGraph** out);
```

#### Tests (15+ novos testes)
- (R)-lactic acid, (S)-lactic acid
- (E)-2-butene, (Z)-2-butene
- Tartaric acid (meso vs chiral)
- Drug molecules: ibuprofen, thalidomide

#### Success Criteria
- 15/15 tests passing
- Correctly distinguish all stereoisomers
- Match RDKit labels 100%

---

### **SPRINT 3: LogP (Lipophilicity)** (12-25 jan 2026)

#### Goals
- [ ] Implementar Wildman-Crippen LogP
- [ ] Atom-type contributions
- [ ] Validation vs experimental data

#### Tasks
```c
// Wildman & Crippen (1999) J. Chem. Inf. Model.
float smiles_logp_wildman(const SmilesGraph*);

// Atom contributions (68 atom types)
typedef struct {
    SmilesAtomType type;
    int neighbors;
    int hydrogens;
    float contribution;
} LogPAtomType;
```

#### Tests (25+ testes)
- Simple molecules: methane, ethanol, benzene
- Drugs: aspirin, ibuprofen, paracetamol
- Correlation with Tox21 experimental data (r > 0.85)

#### Dataset
- Tox21: 7,831 molecules with experimental LogP
- Compare with RDKit `Descriptors.MolLogP()`

#### Success Criteria
- Correlation coefficient > 0.85 vs experimental
- Mean absolute error < 0.5 log units
- Performance: < 10% overhead on parsing

---

### **SPRINT 4: TPSA e HBD/HBA** (26 jan - 8 fev 2026)

#### Goals
- [ ] Topological Polar Surface Area (Ertl 2000)
- [ ] H-bond donors/acceptors counting
- [ ] BBB permeability prediction

#### Tasks
```c
// Ertl et al. (2000) J. Med. Chem.
float smiles_tpsa(const SmilesGraph*);

// H-bond analysis
int smiles_hbd_count(const SmilesGraph*);  // Donors
int smiles_hba_count(const SmilesGraph*);  // Acceptors

// Predictions
bool smiles_is_bbb_permeable(const SmilesGraph*);  // TPSA < 90 Ų
bool smiles_is_orally_bioavailable(const SmilesGraph*);  // TPSA < 140 Ų
```

#### Tests (20+ testes)
- Simple molecules: water, ethanol, acetic acid
- Drugs: aspirin, morphine, dopamine
- BBB: caffeine (yes), morphine (no)

#### Success Criteria
- Correlation with RDKit > 0.95
- Correctly classify BBB permeability (> 80% accuracy)

---

### **SPRINT 5: Lipinski Rule of Five** (9-22 fev 2026)

#### Goals
- [ ] Implementar todas as 5 regras
- [ ] Drug-likeness classification
- [ ] Molecular weight exato

#### Tasks
```c
typedef struct {
    float molecular_weight;  // <= 500 Da
    float logp;              // <= 5
    int hbd_count;           // <= 5
    int hba_count;           // <= 10
    int rotatable_bonds;     // <= 10
    int aromatic_rings;
    bool passes_lipinski;
    int violations;
} LipinskiProfile;

LipinskiProfile smiles_lipinski_analysis(const SmilesGraph*);
bool smiles_is_drug_like(const SmilesGraph*);
```

#### Tests (15+ testes)
- Pass: aspirin, ibuprofen, atorvastatin
- Fail: taxol (MW > 500), amphotericin B (> 2 violations)
- Edge cases: molecules with exactly 5 HBD

#### Success Criteria
- 100% agreement with RDKit on Tox21 dataset
- Fast: < 5% overhead on parsing

---

### **SPRINT 6: SSSR Otimizado** (23 fev - 8 mar 2026)

#### Goals
- [ ] Substituir BFS ingênuo por Tarjan/Figueras
- [ ] Reduzir degradação de 66% para < 20%
- [ ] Benchmarks honestos

#### Tasks
```c
// ANTES: O(E²) BFS por aresta
// DEPOIS: O(V+E) DFS com back edges

// Tarjan (1972) - Depth-first search and linear graph algorithms
bool smiles_detect_rings_tarjan(SmilesGraph* graph);

// Ou: Figueras (1996) - Ring perception JCIM
bool smiles_detect_rings_figueras(SmilesGraph* graph);
```

#### Performance Goals
- **Parsing puro**: 1.36M mol/s (baseline)
- **Parsing + SSSR atual**: 450k mol/s (66% degradation) ❌
- **Parsing + SSSR novo**: > 1.1M mol/s (< 20% degradation) ✅

#### Tests
- Benchmark Tox21 (7,831 molecules)
- Compare with RDKit SSSR
- Memory profiling (no leaks)

---

## 📊 BENCHMARKS HONESTOS

### Metodologia Revisada

#### 1. Parsing Puro (Fair Comparison)
```python
# libsml
start = time()
for smiles in dataset:
    g = smiles_parse(smiles)
    smiles_graph_free(g)
end = time()

# RDKit (no sanitization)
start = time()
for smiles in dataset:
    mol = Chem.MolFromSmiles(smiles, sanitize=False)
end = time()
```

#### 2. Parsing + Validation
```python
# libsml (with validation)
for smiles in dataset:
    g = smiles_parse(smiles)
    valid = (smiles_validate_valence(g) and
             smiles_validate_geometry(g) and
             smiles_validate_stereochemistry(g))
    smiles_graph_free(g)

# RDKit (default sanitization)
for smiles in dataset:
    mol = Chem.MolFromSmiles(smiles, sanitize=True)
```

#### 3. Full Pipeline (Properties)
```python
# libsml
for smiles in dataset:
    g = smiles_parse(smiles)
    smiles_detect_rings(g)
    logp = smiles_logp_wildman(g)
    tpsa = smiles_tpsa(g)
    lipinski = smiles_lipinski_analysis(g)
    smiles_graph_free(g)

# RDKit
for smiles in dataset:
    mol = Chem.MolFromSmiles(smiles)
    logp = Descriptors.MolLogP(mol)
    tpsa = Descriptors.TPSA(mol)
    # ...
```

### Expected Results (Honest)
```markdown
| Operation              | libsml    | RDKit   | Speedup | Notes              |
|------------------------|-----------|---------|---------|-------------------|
| Parsing (no validation)| 1.36M/s   | ~100k/s | 13.6x   | Fair: both parse  |
| Parsing + validation   | ~800k/s   | ~11k/s  | 72x     | Both validate     |
| Parsing + SSSR         | 1.1M/s    | ~10k/s  | 110x    | Optimized SSSR    |
| LogP calculation       | ~900k/s   | ~8k/s   | 112x    | After Sprint 3    |
| Full pipeline          | ~700k/s   | ~5k/s   | 140x    | All properties    |
```

**Claim Honesto**: "libsml é 10-140x mais rápido que RDKit dependendo da operação"  
(Não "21-123x" baseado em comparação injusta)

---

## 📖 IMPACTO NA TESE

### Capítulo 2: Fundamentação Teórica
**Adicionar:**
- Teoria de hibridização (Pauling 1931)
- Regras CIP (Cahn 1966)
- Wildman-Crippen LogP (1999)
- Ertl TPSA (2000)
- Lipinski Rule of Five (1997)

### Capítulo 3: Revisão Bibliográfica
**Expandir:**
- Comparação honesta: libsml vs RDKit vs CDK vs OpenBabel
- Trade-offs: performance vs completude química
- Nicho: biblioteca ultra-rápida para high-throughput screening

### Capítulo 4: Metodologia
**Refatorar:**
- Benchmarking methodology (fair comparisons)
- Validation strategy (unit tests + correlation with RDKit)
- Datasets: Tox21, ChEMBL, GDB-17

### Capítulo 5: Resultados
**Dados honestos:**
- Parsing: 13.6x faster than RDKit ✅
- Validation: 72x faster ✅
- Full pipeline: 140x faster ✅
- Chemical correctness: correlation > 0.85 with experimental ✅

### Capítulo 6: Discussão
**Honestidade científica:**
- "libsml trades completeness for speed"
- "Ideal for high-throughput screening, not structure elucidation"
- "Future work: add missing features (3D conformers, force fields)"

---

## ✅ MÉTRICAS DE SUCESSO (3 meses)

### Código
- [ ] 250+ testes (179 → 250, +71)
- [ ] 50+ APIs (35 → 50, +15)
- [ ] < 6,000 linhas (4,200 → 6,000, +1,800)
- [ ] Zero memory leaks (mantido)

### Performance
- [ ] Parsing: > 1.3M mol/s (mantido)
- [ ] SSSR: > 1.1M mol/s (800k → 1.1M, +37%)
- [ ] LogP: > 900k mol/s (novo)
- [ ] Full pipeline: > 700k mol/s (novo)

### Química
- [ ] Correlation LogP: > 0.85 vs experimental
- [ ] Correlation TPSA: > 0.95 vs RDKit
- [ ] Lipinski: 100% agreement vs RDKit
- [ ] Stereochemistry: 100% match RDKit labels

### Tese
- [ ] Capítulo 2: Fundamentação completa
- [ ] Capítulo 3: Comparação honesta
- [ ] Capítulo 4: Metodologia rigorosa
- [ ] Capítulo 5: Resultados validados
- [ ] Capítulo 6: Discussão científica

---

## 🚀 PRÓXIMA AÇÃO IMEDIATA

**AGORA (hoje):**
1. Commitar `PERFORMANCE_ANALYSIS.md` e este plano
2. Começar Sprint 1: Hibridização

**Primeira tarefa (1-2 horas):**
```c
// tests/unit/test_hybridization.c
void test_methane_sp3(void);
void test_ethene_sp2(void);
void test_ethyne_sp(void);
void test_benzene_sp2_aromatic(void);

// include/smiles.h
SmilesHybridization smiles_atom_hybridization(const SmilesGraph* g, int atom);
```

**Objetivo:** 4 testes passando até o final do dia.

---

**Lema:** "Química correta primeiro, otimização depois. Benchmarks honestos sempre." 🔬
