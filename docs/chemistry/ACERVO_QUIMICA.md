# 📚 ACERVO OBJETIVO DE QUÍMICA PARA libsml

**Objetivo:** Guia completo dos conceitos de química necessários para entender o projeto libsml, com conexões diretas ao código.

**Público-alvo:** Desenvolvedores aprendendo quimioinformática, estudantes de química computacional.

---

## 📖 ÍNDICE

1. [Ligações Químicas](#seção-1-ligações-químicas)
2. [Estrutura Molecular](#seção-2-estrutura-molecular)
3. [Isomeria e Estereoquímica](#seção-3-isomeria-e-estereoquímica)
4. [Aromaticidade](#seção-4-aromaticidade)
5. [Ligações Não-Covalentes](#seção-5-ligações-não-covalentes)
6. [Propriedades Farmacocinéticas](#seção-6-propriedades-farmacocinéticas)
7. [Análise de Estrutura](#seção-7-análise-de-estrutura)
8. [Tabela de Referência Rápida](#seção-8-resumo-rápido---tabela-de-referência)

---

## 🎯 SEÇÃO 1: LIGAÇÕES QUÍMICAS

### 1.1 Hibridização de Orbitais

**Definição objetiva:**
Mistura de orbitais atômicos (s, p, d) para formar orbitais híbridos equivalentes.

**Tipos:**

| Hibridização | Orbitais | Geometria | Ângulo | Exemplo |
|--------------|----------|-----------|--------|---------|
| **sp³** | 1s + 3p | Tetraédrica | 109.5° | CH₄ (metano) |
| **sp²** | 1s + 2p | Trigonal planar | 120° | C₂H₄ (eteno) |
| **sp** | 1s + 1p | Linear | 180° | C₂H₂ (etino) |

**No código:**
```c
// include/smiles.h:4580
typedef enum {
    SMILES_SP3,   // C com 4 ligações simples (σ)
    SMILES_SP2,   // C com 1 dupla ligação (σ + π)
    SMILES_SP     // C com 1 tripla ligação (σ + 2π)
} SmilesHybridization;

// Exemplo: CH₂=CH₂ (eteno)
// C da dupla = sp² (3σ + 1π)
```

**Visualização:**
```
sp³:    H               sp²:    H          sp:   H-C≡C-H
       /                       /                  |
  H-C-H                    C=C                  linear
       \                       \
        H                       H
```

**Como identificar no SMILES:**
- `C` (aliphatic) → normalmente sp³
- `C=C` → sp²
- `C#C` → sp

---

### 1.2 Ligações Sigma (σ) e Pi (π)

**Definição objetiva:**

| Tipo | Formação | Densidade Eletrônica | Rotação? |
|------|----------|---------------------|----------|
| **σ** | Sobreposição frontal | No eixo da ligação | ✅ Permite rotação |
| **π** | Sobreposição lateral | Acima/abaixo do eixo | ❌ Impede rotação |

**Regra prática:**
- Ligação simples = 1σ
- Ligação dupla = 1σ + 1π
- Ligação tripla = 1σ + 2π

**No código:**
```c
// include/smiles.h:100
typedef enum {
    SMILES_BOND_SINGLE = 1,   // 1σ
    SMILES_BOND_DOUBLE = 2,   // 1σ + 1π
    SMILES_BOND_TRIPLE = 3,   // 1σ + 2π
    SMILES_BOND_AROMATIC = 4  // 1.5 ordem (deslocalizado)
} SmilesBondType;
```

**Exemplo prático:**
```c
smiles_parse("C=C");  // Eteno: C-C tem 1σ + 1π
smiles_parse("C#C");  // Etino: C-C tem 1σ + 2π
```

---

## 🔬 SEÇÃO 2: ESTRUTURA MOLECULAR

### 2.1 Valência

**Definição objetiva:**
Número de ligações que um átomo pode formar.

**Regra dos Octetos:**

| Átomo | Valência Normal | Exceções Comuns |
|-------|----------------|-----------------|
| **C** | 4 | Carbocátions (C⁺ = 3 ligações) |
| **N** | 3 | Cátions (NH₄⁺ = 4), Nitrenos (1) |
| **O** | 2 | Oxônio (H₃O⁺ = 3) |
| **S** | 2 | Sulfato (SO₄²⁻ = 6) |
| **P** | 3 ou 5 | PCl₃ (3), PCl₅ (5) |
| **F, Cl, Br, I** | 1 | Hipervalência em I (IF₇ = 7) |

**No código:**
```c
// tests/unit/test_valence.c:42
static const int NORMAL_VALENCE[] = {
    [SMILES_ATOM_C] = 4,
    [SMILES_ATOM_N] = 3,
    [SMILES_ATOM_O] = 2,
    [SMILES_ATOM_S] = 2,
    [SMILES_ATOM_P] = 3,  // ou 5
    [SMILES_ATOM_F] = 1,
    [SMILES_ATOM_CL] = 1,
    [SMILES_ATOM_BR] = 1,
    [SMILES_ATOM_I] = 1
};

// Validação:
bool smiles_validate_valence(const SmilesGraph* graph);

// Exemplo de erro:
smiles_parse("C(C)(C)(C)(C)(C)");  // ERRO: C hexavalente!
```

**Cálculo de valência:**
```
Valência = ligações σ + ligações π + hidrogênios implícitos
```

---

### 2.2 Carga Formal

**Definição objetiva:**
Carga hipotética se elétrons fossem distribuídos igualmente.

**Fórmula:**
```
Carga Formal = V - (L + ½S)

Onde:
V = elétrons de valência do átomo livre
L = elétrons não-ligantes (pares solitários)
S = elétrons compartilhados (ligações)
```

**Exemplos:**

| Molécula | Átomo | V | L | S | CF |
|----------|-------|---|---|---|----|
| NH₄⁺ | N | 5 | 0 | 8 | +1 |
| O₂ | O | 6 | 4 | 4 | 0 |
| CO₃²⁻ | O (dupla) | 6 | 4 | 4 | 0 |
| CO₃²⁻ | O (simples) | 6 | 6 | 2 | -1 |

**No código:**
```c
// include/smiles.h:120
typedef struct {
    SmilesAtomType type;
    int charge;          // Carga formal
    int hydrogen_count;  // H implícitos
    // ...
} SmilesAtom;

// Parsing de cargas:
smiles_parse("[NH4+]");   // Amônio: N com carga +1
smiles_parse("[O-]");     // Óxido: O com carga -1
smiles_parse("C[O-]");    // Metóxido: CH₃-O⁻
```

---

### 2.3 Geometria Molecular (VSEPR)

**Teoria VSEPR:** Valence Shell Electron Pair Repulsion
Pares de elétrons se repelem → geometria que minimiza repulsão.

**Tabela de Geometrias:**

| Pares Totais | Pares Ligantes | Pares Solitários | Geometria | Ângulo | Exemplo |
|--------------|----------------|------------------|-----------|--------|---------|
| 2 | 2 | 0 | Linear | 180° | CO₂ |
| 3 | 3 | 0 | Trigonal planar | 120° | BF₃ |
| 3 | 2 | 1 | Angular | ~120° | SO₂ |
| 4 | 4 | 0 | Tetraédrica | 109.5° | CH₄ |
| 4 | 3 | 1 | Piramidal | ~107° | NH₃ |
| 4 | 2 | 2 | Angular | ~104° | H₂O |

**No código:**
```c
// Exemplo: detectar geometria de um átomo
int count_neighbors(const SmilesGraph* g, int atom_idx);
int count_lone_pairs(const SmilesAtom* atom);

// CH₄: 4 vizinhos, 0 pares solitários → tetraédrica
// NH₃: 3 vizinhos, 1 par solitário → piramidal
// H₂O: 2 vizinhos, 2 pares solitários → angular
```

---

## 🌀 SEÇÃO 3: ISOMERIA E ESTEREOQUÍMICA

### 3.1 Tipos de Isômeros

**Classificação:**

```
Isômeros (mesma fórmula molecular)
│
├── Isômeros Estruturais (conectividade diferente)
│   ├── Cadeia: CH₃-CH₂-CH₃ vs CH₃-CH(CH₃)₂
│   ├── Posição: CH₃-CH₂-OH vs CH₃-O-CH₃
│   └── Função: CH₃-CHO vs CH₂=CH-OH
│
└── Estereoisômeros (mesma conectividade, arranjo 3D diferente)
    ├── Enantiômeros (imagens especulares não sobreponíveis)
    │   └── Exemplo: (R)-lactic acid vs (S)-lactic acid
    │
    └── Diastereoisômeros (não são imagens especulares)
        ├── Geométricos (cis/trans, E/Z)
        └── Múltiplos centros quirais
```

**Exemplos práticos:**

| SMILES | Nome | Tipo |
|--------|------|------|
| `CCO` | Etanol | - |
| `COC` | Éter dimetílico | Isômero de cadeia do etanol |
| `C[C@H](O)Cl` | (S)-2-cloropropanol | Enantiômero |
| `C[C@@H](O)Cl` | (R)-2-cloropropanol | Enantiômero |

---

### 3.2 Quiralidade

**Definição objetiva:**
Molécula quiral = não sobreponível à sua imagem especular.

**Centro quiral (carbono assimétrico):**
Carbono ligado a 4 grupos diferentes.

**Identificação:**
```c
// Exemplo: C[C@H](O)Cl
//          CH₃-C*H(OH)-Cl
//               ↑
//          centro quiral (4 grupos diferentes)
```

**Notação em SMILES:**
- `@` = anti-horário (contrário ao relógio)
- `@@` = horário (sentido do relógio)

**No código:**
```c
// include/smiles.h:130
typedef enum {
    SMILES_CHIRALITY_NONE,
    SMILES_CHIRALITY_CCW,    // @ (counterclockwise)
    SMILES_CHIRALITY_CW,     // @@ (clockwise)
    SMILES_CHIRALITY_R,      // Sistema CIP
    SMILES_CHIRALITY_S       // Sistema CIP
} SmilesChirality;

// Detecção automática:
void smiles_assign_cip_chirality(SmilesGraph* graph);
```

**Regra CIP (Cahn-Ingold-Prelog):**
1. Ordenar substituintes por número atômico (maior = prioridade)
2. Olhar do substituinte de menor prioridade
3. Sentido 1→2→3: horário = R, anti-horário = S

---

### 3.3 Isomeria Geométrica (E/Z)

**Aplicação:** Duplas ligações C=C (não há rotação!)

**Nomenclatura antiga vs nova:**

| Antiga | Nova (E/Z) | Critério |
|--------|-----------|----------|
| cis | Z (zusammen = junto) | Grupos prioritários do MESMO lado |
| trans | E (entgegen = oposto) | Grupos prioritários em lados OPOSTOS |

**Exemplo:**
```
    H       H              H       CH₃
     \     /                \     /
      C=C           vs       C=C
     /     \                /     \
   CH₃     CH₃            CH₃      H

   cis-2-buteno           trans-2-buteno
   (Z)-2-buteno           (E)-2-buteno
```

**No código:**
```c
// SMILES não distingue automaticamente E/Z, mas pode marcar:
smiles_parse("C/C=C/C");   // trans (E)
smiles_parse("C/C=C\\C");  // cis (Z)
```

---

## 🔥 SEÇÃO 4: AROMATICIDADE

### 4.1 Regra de Hückel

**Definição objetiva:**
Um sistema cíclico, planar e conjugado é **aromático** se tiver **4n+2 elétrons π**.

**Fórmula:**
```
Número de elétrons π = 4n + 2
n = 0, 1, 2, 3, ...

n=0 → 2 elétrons (não ocorre em anéis)
n=1 → 6 elétrons (benzeno) ✅
n=2 → 10 elétrons (naftaleno) ✅
n=3 → 14 elétrons (antraceno) ✅
```

**Antiaromático:** 4n elétrons π (instável!)
```
n=1 → 4 elétrons (ciclobutadieno) ❌
n=2 → 8 elétrons (ciclooctatetraeno) ❌
```

**Exemplos:**

| Molécula | SMILES | Elétrons π | 4n+2? | Aromático? |
|----------|--------|-----------|-------|------------|
| Benzeno | `c1ccccc1` | 6 | 4(1)+2 ✅ | SIM |
| Piridina | `c1ccncc1` | 6 | 4(1)+2 ✅ | SIM |
| Pirrol | `c1cc[nH]c1` | 6 | 4(1)+2 ✅ | SIM |
| Furano | `c1ccoc1` | 6 | 4(1)+2 ✅ | SIM |
| Ciclobutadieno | `C1=CC=C1` | 4 | 4(1) ❌ | NÃO |

**No código:**
```c
// include/smiles.h:2149
static int count_pi_electrons_in_ring(const SmilesAtom* atom, int ring_size) {
    switch (atom->type) {
        case SMILES_ATOM_C:
            return 1;  // Carbono sp²: 1 π elétron

        case SMILES_ATOM_N:
            if (ring_size == 5 || ring_size == 7) {
                return 2;  // Pirrol: par solitário PARTICIPA (em p)
            }
            return 1;  // Piridina: par solitário NÃO participa (em sp²)

        case SMILES_ATOM_O:
        case SMILES_ATOM_S:
            return 2;  // Furano/tiofeno: par solitário participa
    }
}

// Validação:
static bool is_ring_aromatic(const SmilesGraph* graph,
                             const int* ring_atoms,
                             int ring_size) {
    int pi_electrons = 0;
    for (int i = 0; i < ring_size; i++) {
        pi_electrons += count_pi_electrons_in_ring(&atom, ring_size);
    }

    // Checa 4n+2
    return (pi_electrons - 2) % 4 == 0;
}
```

---

### 4.2 Diferença: Nitrogênio em Pirrol vs Piridina

**CRUCIAL para entender o código!**

**Pirrol (5 membros):**
```
     H
     |
   N
  / \
 C   C
 ||  ||
 C---C

- N é sp²
- Par solitário está em orbital p (PARTICIPA no sistema π)
- Contribui 2 elétrons π
- Total: 4C(1π cada) + N(2π) = 6π ✅
```

**Piridina (6 membros):**
```
     N
    /|\
   C | C
   || ||
   C---C
    \ /
     C

- N é sp²
- Par solitário está em orbital sp² (NÃO participa no sistema π)
- Contribui 1 elétron π
- Total: 5C(1π cada) + N(1π) = 6π ✅
```

**Por que a diferença?**
- **Pirrol:** Precisa do par solitário do N para completar 6π (aromático)
- **Piridina:** Já tem 6π sem o par solitário do N

**No código:**
```c
// A função acima usa ring_size para decidir!
if (ring_size == 5 || ring_size == 7) {
    return 2;  // Anel menor → par solitário precisa participar
}
return 1;  // Anel maior (6) → já é aromático sem o par
```

---

## 🔗 SEÇÃO 5: LIGAÇÕES NÃO-COVALENTES

### 5.1 Ligação de Hidrogênio

**Definição objetiva:**
Interação entre H ligado a átomo eletronegativo (doador) e par solitário de outro átomo (aceptor).

**Força:** 5-30 kJ/mol (10x mais fraca que covalente)

**Critérios:**
- **Doador:** H ligado a F, O, N
- **Aceptor:** F, O, N (com par solitário)
- **Geometria:** Aproximadamente linear (D-H···A)

**Exemplos:**

| Molécula | Doador | Aceptor | Ligação H |
|----------|--------|---------|-----------|
| H₂O | O-H | :O | H₂O···HOH |
| DNA | N-H (guanina) | N: (citosina) | G-C base pair |
| Proteínas | N-H (amida) | O=C (carbonila) | α-helix |

**No código:**
```c
// include/smiles.h:4700
int smiles_count_hbond_donors(const SmilesGraph* graph) {
    // Conta: -OH, -NH, -NH₂, -SH
    int count = 0;
    for (cada átomo) {
        if (tipo == O || tipo == N) {
            if (tem hidrogênio ligado) count++;
        }
    }
    return count;
}

int smiles_count_hbond_acceptors(const SmilesGraph* graph) {
    // Conta: O, N (com par solitário)
    // Exclui: N+ (sem par solitário)
}
```

**Regra de Lipinski:**
- Doadores ≤ 5
- Aceptores ≤ 10
Para boa biodisponibilidade oral.

---

### 5.2 Halogen Bonding (Ligação de Halogênio)

**Definição objetiva:**
Interação entre região positiva de halogênio (σ-hole) e região negativa de outro átomo.

**σ-hole:**
```
    δ+  (região eletrofílica)
     |
   C-X  (X = Cl, Br, I)
     |
    δ-  (região nucleofílica - cintura)
```

**Por que existe?**
- Polarização da ligação C-X
- Orbitais p vazios no halogênio
- Anisotropia de densidade eletrônica

**Força:** 5-180 kJ/mol (mais forte que ligação H!)

**Geometria:**
```
R-X···Y  (aproximadamente linear)
  θ ≈ 180° (ideal)
```

**No código:**
```c
// Sprint 1 do TCC!
typedef struct {
    int bond_count;
    float avg_strength;      // kJ/mol
    bool is_sigma_hole;      // True se geometria linear
    int halogen_type;        // Cl < Br < I (força cresce)
} HalogenBondResult;

HalogenBondResult smiles_detect_halogen_bonds(const SmilesGraph* graph) {
    // 1. Identificar halogênios (Cl, Br, I)
    // 2. Verificar se ligado a grupo eletronegativo (CF₃-I)
    // 3. Buscar aceptores próximos (N, O)
    // 4. Checar geometria (linear = melhor)
}
```

**Aplicações:**
- Design de fármacos (ligação mais forte que H)
- Cristalografia (engineering de cristais)
- Catálise organometálica

---

## 💊 SEÇÃO 6: PROPRIEDADES FARMACOCINÉTICAS

### 6.1 Regra de Lipinski (Rule of Five)

**Objetivo:** Prever se uma molécula pode ser fármaco oral.

**5 Regras:**
```
1. Massa Molecular ≤ 500 Da
2. LogP ≤ 5 (lipofilia)
3. Doadores de H ≤ 5
4. Aceptores de H ≤ 10
5. Ligações rotáveis ≤ 10 (flexibilidade)
```

**Se violar ≥2 regras → provavelmente NÃO será fármaco oral.**

**No código:**
```c
// include/smiles.h:4750
typedef struct {
    bool passes_rule;
    int violations;          // Número de violações
    float molecular_weight;  // Da
    float logP;              // Coef. partição
    int hbd_count;           // H-bond donors
    int hba_count;           // H-bond acceptors
    int rotatable_bonds;     // Ligações rotáveis
} LipinskiResult;

LipinskiResult smiles_lipinski_rule_of_five(const SmilesGraph* graph);
```

**Exemplo:**
```c
// Aspirina: CC(=O)Oc1ccccc1C(=O)O
LipinskiResult result = smiles_lipinski_rule_of_five(graph);
// MW = 180 Da ✅
// LogP ≈ 1.2 ✅
// HBD = 1 ✅
// HBA = 4 ✅
// Passes: TRUE (bom fármaco oral)
```

---

### 6.2 TPSA (Topological Polar Surface Area)

**Definição objetiva:**
Soma das áreas superficiais de átomos polares (N, O).

**Unidade:** Ų (angstrom quadrado)

**Regra prática:**
- TPSA < 60 Ų → alta permeabilidade (BBB - barreira hematoencefálica)
- TPSA < 140 Ų → boa absorção oral
- TPSA > 140 Ų → baixa permeabilidade

**Contribuições atômicas:**

| Átomo | Hibridização | TPSA (Ų) |
|-------|-------------|----------|
| N (sp³) | -NH₂, -NH- | 12.03 |
| N (sp²) | =N-, aromático | 12.89 |
| N (sp) | -N≡ | 23.79 |
| O (sp³) | -OH, -O- | 12.53 |
| O (sp²) | =O | 17.07 |
| O (sp²) aromático | furano | 13.14 |

**No código:**
```c
// include/smiles.h:4900
float smiles_calculate_tpsa(const SmilesGraph* graph) {
    float tpsa = 0.0;

    for (cada átomo N ou O) {
        switch (hibridização) {
            case SP3:
                if (N) tpsa += 12.03;
                if (O) tpsa += 12.53;
                break;
            case SP2:
                if (N) tpsa += 12.89;
                if (O && dupla_ligação) tpsa += 17.07;
                if (O && aromático) tpsa += 13.14;
                break;
            case SP:
                if (N) tpsa += 23.79;
                break;
        }
    }
    return tpsa;
}
```

**Exemplo:**
```c
// Cafeína: CN1C=NC2=C1C(=O)N(C(=O)N2C)C
// 4 N aromáticos: 4 × 12.89 = 51.56
// 2 O carbonílicos: 2 × 17.07 = 34.14
// Total: 85.7 Ų → boa permeabilidade BBB ✅
```

---

### 6.3 LogP (Coeficiente de Partição)

**Definição objetiva:**
Log da razão de concentrações em octanol/água.

**Fórmula:**
```
LogP = log₁₀(C_octanol / C_água)
```

**Interpretação:**
- LogP > 0 → Lipofílico (prefere octanol = membranas)
- LogP < 0 → Hidrofílico (prefere água = plasma)
- LogP ideal para fármacos: 0-3

**Método de Wildman-Crippen:**
Soma de contribuições fragmentais.

| Fragmento | Contribuição LogP |
|-----------|-------------------|
| C alifático | +0.211 |
| C aromático | +0.285 |
| N amina | -1.019 |
| O álcool | -0.447 |
| O carbonila | -0.150 |
| F | +0.363 |
| Cl | +0.939 |
| Br | +1.100 |

**No código:**
```c
// include/smiles.h:4800
float smiles_calculate_logp(const SmilesGraph* graph) {
    float logp = 0.0;

    for (cada átomo) {
        logp += contribuição_wildman_crippen(átomo, vizinhos);
    }

    return logp;
}
```

**Exemplo:**
```c
// Etanol: CCO
// 2C alifáticos: 2 × 0.211 = 0.422
// 1O álcool: -0.447
// LogP ≈ -0.025 (ligeiramente hidrofílico) ✅
```

---

## 🧬 SEÇÃO 7: ANÁLISE DE ESTRUTURA

### 7.1 Detecção de Anéis (SSSR)

**SSSR:** Smallest Set of Smallest Rings

**Objetivo:** Encontrar o conjunto mínimo de anéis que descreve a molécula.

**Fórmula de Euler:**
```
R = E - V + 1

R = número de anéis (cyclomatic number)
E = número de ligações
V = número de átomos
```

**Exemplo:**
```c
// Benzeno: c1ccccc1
// V = 6 átomos
// E = 6 ligações
// R = 6 - 6 + 1 = 1 anel ✅

// Naftaleno: c1ccc2ccccc2c1
// V = 10
// E = 11
// R = 11 - 10 + 1 = 2 anéis ✅
```

**No código:**
```c
// include/smiles.h:2007
bool smiles_detect_rings(SmilesGraph* graph) {
    // 1. Calcular R esperado (Euler)
    int expected_rings = (graph->num_edges / 2) - graph->num_atoms + 1;

    // 2. DFS para encontrar ciclos
    smiles_dfs_find_cycles(...);

    // 3. Salvar em graph->ring_atoms, graph->ring_sizes
}
```

**Algoritmo (simplificado):**
1. DFS a partir de cada átomo
2. Se encontrar caminho de volta → anel!
3. Guardar menor caminho (SSSR)

---

### 7.2 Contagem de Ligações Rotáveis

**Definição objetiva:**
Ligações simples que permitem rotação livre (não em anéis).

**Critérios:**
- Ligação simples (não dupla/tripla) ✅
- Não em anel ❌
- Não ligação terminal (ex: C-CH₃) ❌

**No código:**
```c
int smiles_count_rotatable_bonds(const SmilesGraph* graph) {
    int count = 0;

    for (cada ligação) {
        if (tipo == SINGLE &&
            !em_anel &&
            !ligação_terminal) {
            count++;
        }
    }
    return count;
}
```

**Exemplo:**
```
CH₃-CH₂-CH₂-CH₃ (butano)
    ↑    ↑
  2 ligações rotáveis (internas)

c1ccccc1 (benzeno)
  0 ligações rotáveis (tudo em anel)
```

---

## 📊 SEÇÃO 8: RESUMO RÁPIDO - TABELA DE REFERÊNCIA

### Tabela Mestra de Conceitos

| Conceito | Fórmula/Regra | Código | Exemplo |
|----------|---------------|--------|---------|
| **Hibridização** | sp³/sp²/sp | `SmilesHybridization` | CH₄ = sp³ |
| **Valência** | C=4, N=3, O=2 | `NORMAL_VALENCE[]` | CH₄ ok, C(C)₅ erro |
| **Carga Formal** | V - (L + ½S) | `atom->charge` | NH₄⁺ = +1 |
| **Aromaticidade** | 4n+2 π elétrons | `is_ring_aromatic()` | Benzeno: 6π ✅ |
| **Quiralidade** | 4 grupos diferentes | `@` ou `@@` | C[C@H](O)Cl |
| **SSSR** | R = E - V + 1 | `smiles_detect_rings()` | Benzeno: R=1 |
| **Lipinski MW** | ≤500 Da | `molecular_weight` | Aspirina: 180 ✅ |
| **Lipinski LogP** | ≤5 | `calculate_logp()` | Etanol: -0.02 ✅ |
| **Lipinski HBD** | ≤5 | `count_hbond_donors()` | Aspirina: 1 ✅ |
| **Lipinski HBA** | ≤10 | `count_hbond_acceptors()` | Aspirina: 4 ✅ |
| **TPSA** | <140 Ų | `calculate_tpsa()` | Cafeína: 85.7 ✅ |
| **Halogen Bond** | R-X···Y linear | `detect_halogen_bonds()` | CF₃I···NH₃ |

---

## 📚 BIBLIOGRAFIA RECOMENDADA

### Livros Essenciais

1. **Química Orgânica**
   - Solomons & Fryhle - "Organic Chemistry" (10ª ed.)
   - McMurry - "Organic Chemistry"

2. **Quimioinformática**
   - Leach & Gillet - "An Introduction to Chemoinformatics"
   - Gasteiger - "Chemoinformatics: A Textbook"

3. **Grafos em Química**
   - Trinajstić - "Chemical Graph Theory"

### Papers Fundamentais

1. Weininger (1988) - "SMILES, a chemical language and information system"
2. OpenSMILES v1.0 Specification (2016) - http://opensmiles.org/
3. Lipinski et al. (1997) - "Experimental and computational approaches to estimate solubility"
4. Wildman & Crippen (1999) - "Prediction of Physicochemical Parameters by Atomic Contributions"
5. Ertl et al. (2000) - "Fast Calculation of Molecular Polar Surface Area"

### Recursos Online

- Khan Academy - Organic Chemistry
- LibreTexts Chemistry - Aromatic Compounds
- RDKit Documentation - https://www.rdkit.org/docs/
- ChEMBL Database - https://www.ebi.ac.uk/chembl/

---

## 🎯 CHECKLIST DE CONHECIMENTO

Ao final dos estudos, você deve conseguir responder:

### Ligações Químicas
- [ ] O que é um carbono sp², sp³ e sp?
- [ ] Diferença entre ligação σ e π?
- [ ] Por que ligação dupla impede rotação?

### Estrutura Molecular
- [ ] Como calcular valência de um átomo?
- [ ] O que é carga formal e como calcular?
- [ ] Diferença entre geometria tetraédrica e piramidal?

### Aromaticidade
- [ ] Como calcular elétrons π em um anel aromático?
- [ ] Por que benzeno (6π) é aromático mas ciclobutadieno (4π) não é?
- [ ] Diferença entre nitrogênio em pirrol vs piridina?

### Estereoquímica
- [ ] O que é um centro quiral e como identificá-lo?
- [ ] Diferença entre enantiômeros e diastereoisômeros?
- [ ] Como aplicar regra CIP para determinar R/S?

### Quimioinformática
- [ ] Como SMILES representa uma dupla ligação?
- [ ] O que é SMILES canônico?
- [ ] Como funciona algoritmo SSSR?

### Propriedades Farmacológicas
- [ ] Quais as 5 regras de Lipinski?
- [ ] Por que TPSA < 140 Ų indica boa permeabilidade?
- [ ] O que significa LogP = 2.5?

### Ligações Não-Covalentes
- [ ] Diferença entre ligação H e halogen bonding?
- [ ] O que é σ-hole?
- [ ] Por que I forma halogen bonds mais fortes que Cl?

---

## 🔄 PRÓXIMAS ETAPAS

1. **Exercícios Práticos:** Trabalhe com moléculas reais do ChEMBL
2. **Visualização:** Use RDKit para visualizar estruturas 3D
3. **Código:** Implemente suas próprias funções de análise
4. **Validação:** Compare resultados com RDKit/OpenBabel

---

**Última atualização:** Dezembro 2025
**Versão:** 1.0
**Autor:** Caio Damasceno Alves
**Licença:** MIT
