# Acervo de Química para a libsml

**Objetivo:** reunir os conceitos de química necessários para entender o projeto
libsml, com conexões diretas ao código.

**Público-alvo:** desenvolvedores aprendendo quimioinformática e estudantes de
química computacional.

**Convenções:** os trechos de código usam a API real dos cabeçalhos
`include/smiles.h` (núcleo), `include/smiles_properties.h` (descritores) e
`include/smiles_algorithms.h` (algoritmos de grafos). Quando um conceito não tem
implementação na libsml, isso é dito explicitamente.

---

## Índice

1. [Ligações Químicas](#secao-1-ligacoes-quimicas)
2. [Estrutura Molecular](#secao-2-estrutura-molecular)
3. [Isomeria e Estereoquímica](#secao-3-isomeria-e-estereoquimica)
4. [Aromaticidade](#secao-4-aromaticidade)
5. [Ligações Não Covalentes](#secao-5-ligacoes-nao-covalentes)
6. [Propriedades Farmacocinéticas](#secao-6-propriedades-farmacocineticas)
7. [Análise de Estrutura](#secao-7-analise-de-estrutura)
8. [Tabela de Referência Rápida](#secao-8-tabela-de-referencia-rapida)

---

## Seção 1: Ligações Químicas

### 1.1 Hibridização de Orbitais

**Definição:** combinação de orbitais atômicos (s, p e, em alguns modelos, d) de
um mesmo átomo para formar orbitais híbridos equivalentes.

| Hibridização | Orbitais | Geometria | Ângulo | Exemplo |
|--------------|----------|-----------|--------|---------|
| **sp³** | 1s + 3p | Tetraédrica | 109,5° | CH₄ (metano) |
| **sp²** | 1s + 2p | Trigonal plana | 120° | C₂H₄ (eteno) |
| **sp** | 1s + 1p | Linear | 180° | C₂H₂ (etino) |

**No código** (`include/smiles.h`):

```c
typedef enum {
    SMILES_SP3,        /* nenhuma ligação pi */
    SMILES_SP2,        /* uma ligação pi */
    SMILES_SP,         /* duas ligações pi */
    SMILES_AROMATIC,   /* átomo marcado como aromático */
    SMILES_UNKNOWN
} SmilesHybridization;

/* smiles_properties.h */
SmilesHybridization smiles_atom_hybridization(const SmilesGraph* graph, int atom_index);
```

A função da libsml decide apenas pelo número de ligações π do átomo; pares de
elétrons livres e conjugação não são considerados (o nitrogênio de uma amida, que
na realidade é aproximadamente sp², é reportado como sp³).

**Como identificar no SMILES:**
- `C` (alifático, só ligações simples) → normalmente sp³
- `C=C` → sp²
- `C#C` → sp
- `c` (minúsculo, aromático) → sp²

---

### 1.2 Ligações Sigma (σ) e Pi (π)

| Tipo | Formação | Densidade eletrônica | Rotação |
|------|----------|---------------------|---------|
| **σ** | Sobreposição frontal | No eixo da ligação | Permite rotação livre |
| **π** | Sobreposição lateral de orbitais p | Acima e abaixo do eixo | Impede a rotação |

**Regra prática:**
- Ligação simples = 1σ
- Ligação dupla = 1σ + 1π
- Ligação tripla = 1σ + 2π

**No código** (`include/smiles.h`):

```c
typedef enum {
    SMILES_BOND_UNDEFINED = 0,
    SMILES_BOND_SINGLE = 1,   /* 1 sigma */
    SMILES_BOND_DOUBLE = 2,   /* 1 sigma + 1 pi */
    SMILES_BOND_TRIPLE = 3,   /* 1 sigma + 2 pi */
    SMILES_BOND_AROMATIC = 4, /* ordem 1,5 (deslocalizada) */
    SMILES_BOND_UP = 5,       /* '/' (estereoquímica de dupla ligação) */
    SMILES_BOND_DOWN = 6      /* '\' */
} SmilesBondType;
```

**Exemplo:**
```c
smiles_parse("C=C");  /* Eteno: a ligação C-C tem 1 sigma + 1 pi */
smiles_parse("C#C");  /* Etino: a ligação C-C tem 1 sigma + 2 pi */
```

---

## Seção 2: Estrutura Molecular

### 2.1 Valência

**Definição:** número de ligações (soma das ordens de ligação, incluindo
hidrogênios) que um átomo forma.

| Átomo | Valência usual | Exceções comuns |
|-------|----------------|-----------------|
| **C** | 4 | Carbocátions e carbânions (3 ligações) |
| **N** | 3 | Íon amônio (NH₄⁺ = 4) |
| **O** | 2 | Íon oxônio (H₃O⁺ = 3) |
| **S** | 2 | Representações hipervalentes: 4 (SO₂), 6 (SF₆, sulfatos) |
| **P** | 3 | Representações hipervalentes: 5 (PCl₅, fosfatos) |
| **F, Cl, Br, I** | 1 | Iodo hipervalente (IF₇ = 7) |

**No código:** a valência-padrão de cada elemento é dada pela função interna
`smiles__get_standard_valence()` (C = 4, N = 3, O = 2, S = 2, P = 3, B = 3,
halogênios = 1). A validação ajusta o limite pela carga formal e admite as
valências expandidas de S, P e I:

```c
bool smiles_validate_valence(const SmilesGraph* graph);

/* smiles_parse() valida a valência por padrão (SMILES_PARSE_VALIDATE_VALENCE) */
SmilesGraph* g = smiles_parse("C(C)(C)(C)(C)C"); /* carbono com 5 vizinhos */
/* g == NULL: valência excedida */
```

**Cálculo:**
```
Valência = soma das ordens das ligações + hidrogênios (explícitos e implícitos)
```

---

### 2.2 Carga Formal

**Definição:** carga atribuída a um átomo supondo que os elétrons de cada ligação
sejam divididos igualmente entre os dois átomos.

**Fórmula:**
```
CF = V - (L + S/2)

V = elétrons de valência do átomo livre
L = elétrons não ligantes (pares livres)
S = elétrons compartilhados em ligações
```

| Espécie | Átomo | V | L | S | CF |
|---------|-------|---|---|---|----|
| NH₄⁺ | N | 5 | 0 | 8 | +1 |
| O₂ | O | 6 | 4 | 4 | 0 |
| CO₃²⁻ | O (dupla) | 6 | 4 | 4 | 0 |
| CO₃²⁻ | O (simples) | 6 | 6 | 2 | -1 |

**No código** (`include/smiles.h`):

```c
typedef struct {
    SmilesAtomType type;
    int charge;          /* carga formal */
    int hydrogen_count;  /* H explícitos escritos em átomos entre colchetes, ex.: [NH4+] */
    /* ... */
} SmilesAtom;

smiles_parse("[NH4+]");   /* Amônio: N com carga +1 */
smiles_parse("[O-]");     /* Íon óxido: O com carga -1 */
smiles_parse("C[O-]");    /* Metóxido: CH3-O(-) */
```

Os hidrogênios implícitos de átomos do subconjunto orgânico (`C`, `N`, `O`...) não
são armazenados em `hydrogen_count`; use `smiles_atom_total_hydrogens()`
(`smiles_properties.h`) para obter o total.

---

### 2.3 Geometria Molecular (VSEPR)

**Teoria VSEPR** (*Valence Shell Electron Pair Repulsion*): os pares de elétrons
da camada de valência se repelem, e a geometria adotada minimiza essa repulsão.

| Pares totais | Pares ligantes | Pares livres | Geometria | Ângulo | Exemplo |
|--------------|----------------|--------------|-----------|--------|---------|
| 2 | 2 | 0 | Linear | 180° | CO₂ |
| 3 | 3 | 0 | Trigonal plana | 120° | BF₃ |
| 3 | 2 | 1 | Angular | ~119° | SO₂ |
| 4 | 4 | 0 | Tetraédrica | 109,5° | CH₄ |
| 4 | 3 | 1 | Piramidal | ~107° | NH₃ |
| 4 | 2 | 2 | Angular | ~104,5° | H₂O |

(Ligações múltiplas contam como um único domínio eletrônico.)

**No código:** a libsml não calcula geometria 3D nem pares livres. O número de
vizinhos explícitos de um átomo é `graph->row_ptr[i + 1] - graph->row_ptr[i]`, e
os hidrogênios vêm de `smiles_atom_total_hydrogens()`; com esses dados e a carga
é possível estimar o número de domínios eletrônicos.

---

## Seção 3: Isomeria e Estereoquímica

### 3.1 Tipos de Isômeros

```
Isômeros (mesma fórmula molecular)
|
+-- Isômeros constitucionais (conectividade diferente)
|   +-- Cadeia:   CH3-CH2-CH2-CH3 (butano) vs CH3-CH(CH3)-CH3 (isobutano)
|   +-- Posição:  CH3-CH2-CH2-OH (propan-1-ol) vs CH3-CH(OH)-CH3 (propan-2-ol)
|   +-- Função:   CH3-CH2-OH (etanol) vs CH3-O-CH3 (éter dimetílico)
|   +-- Tautomeria (caso particular, em equilíbrio): CH3-CHO vs CH2=CH-OH
|
+-- Estereoisômeros (mesma conectividade, arranjo espacial diferente)
    +-- Enantiômeros (imagens especulares não sobreponíveis)
    |   +-- Exemplo: ácido (R)-láctico vs ácido (S)-láctico
    +-- Diastereoisômeros (não são imagens especulares)
        +-- Geométricos (cis/trans, E/Z)
        +-- Moléculas com vários centros estereogênicos
```

| SMILES | Nome | Observação |
|--------|------|------------|
| `CCO` | Etanol | - |
| `COC` | Éter dimetílico | Isômero de função do etanol |
| `C[C@H](O)CC` | (S)-butan-2-ol | Enantiômero |
| `C[C@@H](O)CC` | (R)-butan-2-ol | Enantiômero |

---

### 3.2 Quiralidade

**Definição:** uma molécula é quiral quando não é sobreponível à sua imagem
especular.

**Centro estereogênico (carbono assimétrico):** carbono ligado a quatro grupos
diferentes. No butan-2-ol, `CH3-C*H(OH)-CH2CH3`, o carbono 2 está ligado a H, OH,
CH3 e CH2CH3.

**Notação em SMILES** (OpenSMILES): olhando a partir do primeiro vizinho do átomo
na ordem da string, os demais vizinhos aparecem
- `@` = no sentido anti-horário
- `@@` = no sentido horário

O hidrogênio implícito de `[C@H]` conta como o vizinho logo após o átomo
precedente.

**Regra CIP (Cahn-Ingold-Prelog), resumida:**
1. Ordenar os substituintes por número atômico (maior número = maior prioridade);
   empates são desfeitos comparando os átomos das camadas seguintes.
2. Orientar a molécula com o substituinte de **menor** prioridade apontando para
   trás, **para longe** do observador.
3. Percorrer as prioridades 1 → 2 → 3: sentido horário = R, anti-horário = S.

**No código** (`include/smiles.h`):

```c
typedef enum {
    SMILES_STEREO_NONE,
    SMILES_STEREO_TETRA_CW,   /* armazenado para '@' */
    SMILES_STEREO_TETRA_CCW   /* armazenado para '@@' */
} SmilesStereo;

typedef enum {
    SMILES_CIP_NONE, SMILES_CIP_R, SMILES_CIP_S, SMILES_CIP_E, SMILES_CIP_Z
} SmilesCIPChirality;

bool smiles_assign_cip_chirality(SmilesGraph* graph);
SmilesCIPChirality smiles_get_cip_chirality(const SmilesGraph* graph, int atom_index);
```

**Atenção:** os nomes `TETRA_CW`/`TETRA_CCW` não seguem a convenção do OpenSMILES
(`@` é anti-horário), e `smiles_assign_cip_chirality()` não aplica as regras CIP:
ela converte diretamente `@` em R e `@@` em S, sem ordenar os substituintes. Para
`C[C@H](O)CC`, que é (S)-butan-2-ol, a função retorna R. Não use esses rótulos
como descritores CIP.

---

### 3.3 Isomeria Geométrica (cis/trans e E/Z)

**Aplicação:** ligações duplas C=C (não há rotação livre) e anéis.

| Notação | Critério |
|---------|----------|
| cis / trans | Posição relativa de grupos **iguais** ou de referência: mesmo lado (cis) ou lados opostos (trans) |
| Z / E | Posição relativa dos grupos de **maior prioridade CIP** de cada carbono: mesmo lado (Z, *zusammen*) ou lados opostos (E, *entgegen*) |

As duas notações coincidem em casos simples como o but-2-eno, mas não em geral
(por exemplo, quando os grupos de maior prioridade não são os grupos "iguais").

```
    H       H              H       CH3
     \     /                \     /
      C = C        vs        C = C
     /     \                /     \
   CH3     CH3            CH3      H

   cis-but-2-eno          trans-but-2-eno
   (Z)-but-2-eno          (E)-but-2-eno
```

**No código:** o SMILES codifica a geometria da dupla com ligações direcionais `/`
e `\`:

```c
smiles_parse("C/C=C/C");   /* trans (E)-but-2-eno */
smiles_parse("C/C=C\\C");  /* cis (Z)-but-2-eno; "\\" é a barra invertida em C */
```

`smiles_assign_cip_chirality()` marca a dupla com `SMILES_BOND_STEREO_TRANS` ou
`SMILES_BOND_STEREO_CIS` em `graph->bond_stereos`, comparando os marcadores dos
dois lados. Esse rótulo é relativo aos substituintes marcados no SMILES, não às
prioridades CIP.

---

## Seção 4: Aromaticidade

### 4.1 Regra de Hückel

**Definição:** um sistema monocíclico, plano e totalmente conjugado é
**aromático** se tiver **4n + 2 elétrons π**.

```
Número de elétrons pi = 4n + 2,  n = 0, 1, 2, 3, ...

n = 0 -> 2 elétrons  (cátion ciclopropenila, C3H3+)
n = 1 -> 6 elétrons  (benzeno, piridina, pirrol, furano)
n = 2 -> 10 elétrons (perímetro do naftaleno; 1,6-metano[10]anuleno)
n = 3 -> 14 elétrons (perímetro do antraceno e do fenantreno)
```

A regra é estritamente válida para monociclos; para sistemas policíclicos ela é
aplicada ao perímetro ou a cada anel, como aproximação.

**Antiaromático:** sistema cíclico, plano e conjugado com 4n elétrons π, que é
desestabilizado (ciclobutadieno, 4 elétrons π). O ciclo-octatetraeno (8 elétrons
π) **não** é antiaromático: ele adota uma conformação não plana em forma de banheira
e é simplesmente não aromático.

| Molécula | SMILES | Elétrons π | 4n + 2? | Aromático? |
|----------|--------|-----------|---------|------------|
| Benzeno | `c1ccccc1` | 6 | sim (n = 1) | Sim |
| Piridina | `c1ccncc1` | 6 | sim (n = 1) | Sim |
| Pirrol | `c1cc[nH]c1` | 6 | sim (n = 1) | Sim |
| Furano | `c1ccoc1` | 6 | sim (n = 1) | Sim |
| Ciclobutadieno | `C1=CC=C1` | 4 | não | Não (antiaromático) |

**No código** (`smiles_detect_aromaticity()`, `include/smiles.h`):

- Os candidatos são os **ciclos relevantes** de tamanho 3 a 8 de cada Unique Ring
  Family (ver a Seção 7.1), e não um SSSR particular.
- Um candidato precisa ter pelo menos uma ligação aromática, e todo átomo que não
  foi escrito como aromático precisa poder ser sp² nesse ciclo: um carbono precisa
  de uma dupla no ciclo (contribui 1 elétron π) ou de uma dupla exocíclica, como
  C=O (contribui 0); um heteroátomo precisa ter menos de quatro vizinhos.
- Contagem de elétrons π dos átomos aromáticos: C contribui 1; N contribui 2 em
  anéis de 5 ou 7 átomos (tipo pirrol) e 1 em anéis de 6 (tipo piridina); N⁺
  contribui 1; O, S, Se e Te neutros contribuem 2.
- O ciclo é aromático se o total for 2, 6, 10 ou 14.
- A aromaticidade escrita no SMILES nunca é removida, apenas estendida. Por isso
  `c1ccc1` continua aromático, e uma estrutura de Kekulé sem nenhuma ligação
  aromática (`C1=CC=CC=C1`) não é convertida em aromática.

---

### 4.2 Nitrogênio no Pirrol e na Piridina

**Pirrol (anel de 5 átomos, `c1cc[nH]c1`):**
- o N faz três ligações σ (dois carbonos do anel e o H) e é sp²;
- o par de elétrons livres ocupa o orbital p e **participa** do sistema π;
- contribui com 2 elétrons π: 4 C × 1 + N × 2 = 6 elétrons π.

**Piridina (anel de 6 átomos, `c1ccncc1`):**
- o N faz duas ligações σ no anel e é sp²;
- o par livre ocupa um orbital sp² no plano do anel e **não participa** do sistema
  π (por isso a piridina é básica);
- o orbital p do N contribui com 1 elétron π: 5 C × 1 + N × 1 = 6 elétrons π.

**Por que a diferença?** O fator decisivo é o número de ligações σ do nitrogênio:
com três ligações σ (pirrol), o par livre só pode ficar no orbital p; com duas
(piridina), o orbital p já participa de uma ligação π e o par livre fica no plano.

**No código:** a libsml usa o tamanho do anel como heurística para essa distinção
(N aromático em anel de 5 ou 7 átomos contribui 2 elétrons; em anel de 6, 1). A
heurística acerta os casos comuns, mas também atribui 2 elétrons ao N do tipo
piridina de anéis de 5 átomos, como o N3 do imidazol (`c1c[nH]cn1`), o que daria
7 elétrons π para esse anel. O imidazol escrito em notação aromática continua
aromático porque a aromaticidade da entrada é sempre preservada; o erro de
contagem só afeta a extensão da aromaticidade a outros anéis.

---

## Seção 5: Ligações Não Covalentes

### 5.1 Ligação de Hidrogênio

**Definição:** interação entre um H ligado a um átomo eletronegativo (doador) e um
par de elétrons livre de outro átomo (aceptor).

**Energia típica:** 5 a 30 kJ/mol, cerca de uma ordem de grandeza menor que a de
uma ligação covalente.

**Critérios:**
- **Doador:** H ligado a F, O ou N
- **Aceptor:** F, O ou N com par de elétrons livre
- **Geometria:** aproximadamente linear (D-H···A)

| Sistema | Doador | Aceptor | Exemplo |
|---------|--------|---------|---------|
| Água | O-H | O | H₂O···H-OH |
| DNA | N-H (guanina) | N (citosina) | par de bases G-C |
| Proteínas | N-H (amida) | O=C (carbonila) | hélice α |

**No código** (`smiles_properties.h`):

```c
int smiles_count_hbd(const SmilesGraph* graph); /* soma dos H em O, N e S */
int smiles_count_hba(const SmilesGraph* graph); /* número de átomos de N e O */
```

`smiles_count_hba()` conta todos os N e O, como na definição original de Lipinski
(soma de N e O); ela não exclui N sem par livre disponível, como N⁺ ou o N do
pirrol.

**Regra de Lipinski:** doadores ≤ 5 e aceptores ≤ 10.

---

### 5.2 Ligação de Halogênio

**Definição:** interação atrativa entre uma região de potencial eletrostático
positivo de um halogênio ligado covalentemente (o **buraco σ**, *σ-hole*) e uma
região rica em elétrons de outro átomo (par livre de N ou O, ânion, sistema π).

**Buraco σ:** a densidade eletrônica do halogênio em R-X é anisotrópica. Há uma
região positiva no prolongamento do eixo R-X, do lado oposto a R, e um "cinturão"
negativo perpendicular a esse eixo:

```
             cinturão negativo (delta-)
                    ...
        R --------- X  (+)  ·········  Y
                    ...    buraco sigma
                                (ângulo R-X···Y próximo de 180°)
```

**Origem:** o orbital p do halogênio alinhado com a ligação está parcialmente
despovoado ao longo do eixo, enquanto os pares livres se concentram no plano
perpendicular. O efeito aumenta com a polarizabilidade (I > Br > Cl; F raramente
forma ligações de halogênio) e com grupos retiradores de elétrons ligados a R
(por exemplo, CF₃-I).

**Energia típica:** 5 a 50 kJ/mol, comparável à da ligação de hidrogênio;
complexos com ânions podem ultrapassar esse intervalo.

**No código:** a libsml não implementa detecção de ligações de halogênio.

**Aplicações:** planejamento de fármacos, engenharia de cristais e organocatálise.

---

## Seção 6: Propriedades Farmacocinéticas

### 6.1 Regra dos Cinco de Lipinski

**Objetivo:** estimar se uma molécula tem chance de boa absorção oral por difusão
passiva.

**Os quatro critérios** (todos múltiplos de 5, daí o nome):
```
1. Massa molecular <= 500 Da
2. LogP <= 5
3. Doadores de ligação de hidrogênio <= 5
4. Aceptores de ligação de hidrogênio <= 10
```

Violar dois ou mais critérios indica provável baixa absorção oral. O limite de
**ligações rotáveis ≤ 10** (junto com TPSA ≤ 140 Ų) é um critério distinto,
proposto por Veber et al. (2002), e não faz parte da regra de Lipinski.

**No código** (`smiles_properties.h`):

```c
typedef struct {
    bool passes;             /* no máximo 1 violação */
    int violations;          /* 0-4 */
    float mw;                /* massa molecular (Da) */
    float logp;
    int hbd;
    int hba;
    char violation_msg[512];
} LipinskiResult;

LipinskiResult smiles_lipinski_rule_of_five(const SmilesGraph* graph);
```

**Exemplo:**
```c
SmilesGraph* g = smiles_parse("CC(=O)Oc1ccccc1C(=O)O"); /* Aspirina */
LipinskiResult r = smiles_lipinski_rule_of_five(g);
/* Valores de referência da aspirina (C9H8O4): MW = 180,16 Da, LogP experimental
 * = 1,19, HBD = 1, HBA = 4 -> passa.
 * A libsml retorna mw = 186,21 (conta um H a mais por carbono aromático),
 * logp = 1,11, hbd = 1, hba = 4, passes = true. */
smiles_graph_free(g);
```

---

### 6.2 TPSA (Área de Superfície Polar Topológica)

**Definição:** soma das contribuições de superfície dos átomos polares (N e O e,
opcionalmente, S e P) e dos hidrogênios ligados a eles, calculada a partir da
topologia, sem coordenadas 3D (Ertl, Rohde e Selzer, 2000).

**Unidade:** Ų (angstrom quadrado)

**Regras práticas:**
- TPSA < 90 Ų → penetração na barreira hematoencefálica plausível (fármacos do
  SNC costumam ter < 60-70 Ų)
- TPSA ≤ 140 Ų → boa absorção oral esperada
- TPSA > 140 Ų → baixa permeabilidade

**Algumas contribuições da tabela de Ertl:**

| Fragmento | Exemplo | TPSA (Ų) |
|-----------|---------|----------|
| -NH₂ | amina primária | 26,02 |
| -NH- | amina secundária | 12,03 |
| N terciário, três ligações simples | amina terciária | 3,24 |
| =N- (alifático) | imina | 12,36 |
| N≡ | nitrila | 23,79 |
| n aromático (dois vizinhos) | piridina | 12,89 |
| [nH] aromático | pirrol | 15,79 |
| -OH | álcool, fenol | 20,23 |
| -O- | éter, éster | 9,23 |
| =O | carbonila | 17,07 |
| o aromático | furano | 13,14 |

**No código:** `smiles_calculate_tpsa()` (`smiles_properties.h`) é uma versão
simplificada: escolhe a contribuição pelo grau do átomo, pelas duplas e triplas e
pelos hidrogênios implícitos (inferidos do grau), sem casamento de padrões SMARTS.
Por isso alguns fragmentos aromáticos recebem valores diferentes da tabela (a
piridina, por exemplo, recebe 12,03).

**Exemplo (cafeína, `CN1C=NC2=C1C(=O)N(C(=O)N2C)C`):** o valor de referência do
PubChem é 58,4 Ų. Somar 12,89 Ų para cada um dos quatro N, como se todos fossem
do tipo piridina, superestima o resultado: três deles estão substituídos por
metila e contribuem bem menos (cerca de 4 a 5 Ų cada).

---

### 6.3 LogP (Coeficiente de Partição)

**Definição:** logaritmo da razão entre as concentrações de uma substância neutra
em octan-1-ol e em água, no equilíbrio.

```
LogP = log10(C_octanol / C_água)
```

**Interpretação:**
- LogP > 0 → lipofílico (prefere a fase orgânica, como membranas)
- LogP < 0 → hidrofílico (prefere a fase aquosa)
- Faixa frequente em fármacos orais: aproximadamente 1 a 3; Lipinski limita a 5

**Método de Wildman-Crippen (1999):** soma de contribuições atômicas, com dezenas
de tipos de átomo definidos pelo elemento e pelo ambiente químico (hidrogênios
incluídos). É o método usado, por exemplo, pelo RDKit.

**No código:** `smiles_calculate_logp()` **não** implementa Wildman-Crippen. Ela
usa um modelo linear sobre a contagem de elementos, ajustado em 26 moléculas:

```
LogP = 0,4415·nC - 0,7146·nO - 0,5941·nN + 0,30·nS + 0,30·nP - 0,0039
```

Halogênios não são contados. Em 7.092 moléculas do ChEMBL, a correlação com o
LogP de Crippen do RDKit foi r² = 0,56.

**Exemplo (etanol, `CCO`):** valor experimental -0,31; a libsml retorna 0,16
(2 × 0,4415 - 0,7146 - 0,0039).

---

## Seção 7: Análise de Estrutura

### 7.1 Percepção de Anéis: SSSR, Ciclos Relevantes e URFs

**Número de anéis (número ciclomático):**
```
R = E - V + C

E = número de ligações
V = número de átomos
C = número de componentes conexos (fragmentos separados por '.')
```

Para uma molécula conexa, `R = E - V + 1`:
- Benzeno (`c1ccccc1`): V = 6, E = 6 → R = 1
- Naftaleno (`c1ccc2ccccc2c1`): V = 10, E = 11 → R = 2

**SSSR** (*Smallest Set of Smallest Rings*): uma **base mínima de ciclos** do
grafo, isto é, R ciclos independentes com a menor soma possível de tamanhos. O
SSSR **não é único** em geral: no biciclo[2.2.2]octano (`C12CCC(CC1)CC2`) há três
anéis de seis átomos, e quaisquer dois deles formam um SSSR. Por isso o SSSR não
deve ser usado como descritor independente da ordem dos átomos.

**Ciclos relevantes** (Vismara, 1997): a união de todas as bases mínimas de
ciclos. É um conjunto único, mas pode crescer exponencialmente em alguns grafos.

**Unique Ring Families (URFs)** (Kolodzik, Urbaczek e Rarey, 2012): agrupam os
ciclos relevantes em famílias; o número de famílias é polinomial e o resultado é
único e independente da ordem dos átomos. É a mesma definição usada pela
RingDecomposerLib (Flachsenberg et al., 2017). No biciclo[2.2.2]octano há 2 anéis
no SSSR e 3 URFs.

**No código** (`include/smiles.h`): `smiles_detect_rings()` (executada quando a
flag `SMILES_PARSE_DETECT_RINGS` está ativa, por exemplo com
`SMILES_PARSE_FULL_VALIDATION`) calcula uma base mínima de ciclos exata, sem
limite de tamanho de anel, escolhida de forma determinística, e as URFs:

```c
SmilesGraph* g = smiles_parse_ex("C12CCC(CC1)CC2", SMILES_PARSE_FULL_VALIDATION);

int n_sssr = g->ring_count;            /* 2: tamanho do SSSR (= E - V + C) */
int n_urf  = smiles_urf_count(g);      /* 3: Unique Ring Families */
int size   = smiles_urf_size(g, 0);    /* 6: tamanho dos ciclos da família 0 */
double nrc = smiles_urf_cycle_count(g, 0); /* ciclos relevantes da família 0 */

/* Anel mínimo que passa por um átomo ou por uma ligação: exato e
 * independente da ordem dos átomos (0 = fora de anel) */
int ra = smiles_atom_smallest_ring(g, 0);
int rb = smiles_bond_smallest_ring(g, 0, 1);

smiles_graph_free(g);
```

Também estão disponíveis `smiles_urf_atoms()`, `smiles_urf_bonds()`,
`smiles_atom_urfs()` e `smiles_urf_enumerate_cycles()`. Os anéis do SSSR ficam em
`g->ring_sizes` e `g->ring_atoms` (cada anel como um ciclo ordenado). Para
descritores que não podem depender da ordem dos átomos, use as URFs, os ciclos
relevantes e os tamanhos de anel mínimo, não o SSSR.

---

### 7.2 Contagem de Ligações Rotáveis

**Definição:** ligações simples, fora de anel, entre dois átomos pesados não
terminais. Definições mais estritas excluem também, por exemplo, a ligação C-N de
amidas e ligações vizinhas a triplas.

**Critérios básicos:**
- ligação simples (não dupla, tripla ou aromática);
- fora de anel;
- nenhum dos dois átomos é terminal (uma ligação C-CH₃ não conta, pois a rotação
  do metila não altera a conformação dos átomos pesados).

**No código:** a libsml não tem uma função de ligações rotáveis, mas os critérios
básicos podem ser escritos com a API existente (requer a percepção de anéis):

```c
/* Exemplo de código do usuário; não faz parte da API da libsml */
static int count_rotatable_bonds(const SmilesGraph* g) {
    int count = 0;
    for (int u = 0; u < g->num_atoms; u++) {
        int deg_u = g->row_ptr[u + 1] - g->row_ptr[u];
        for (int k = g->row_ptr[u]; k < g->row_ptr[u + 1]; k++) {
            int v = g->col_indices[k];
            int deg_v = g->row_ptr[v + 1] - g->row_ptr[v];
            if (u < v && g->bond_types[k] == SMILES_BOND_SINGLE &&
                deg_u > 1 && deg_v > 1 &&
                smiles_bond_smallest_ring(g, u, v) == 0) {
                count++;
            }
        }
    }
    return count;
}
```

**Exemplos:**
```
CH3-CH2-CH2-CH3 (butano, CCCC)
          ^
  1 ligação rotável (a ligação central; as duas C-CH3 são terminais)

c1ccccc1 (benzeno)
  0 ligações rotáveis (todas no anel)
```

---

## Seção 8: Tabela de Referência Rápida

| Conceito | Fórmula/Regra | Código | Exemplo |
|----------|---------------|--------|---------|
| **Hibridização** | sp³/sp²/sp | `smiles_atom_hybridization()` | CH₄ = sp³ |
| **Valência** | C = 4, N = 3, O = 2 | `smiles_validate_valence()` | `C(C)(C)(C)(C)C` é rejeitado |
| **Carga formal** | V - (L + S/2) | `atoms[i].charge` | NH₄⁺ = +1 |
| **Aromaticidade** | 4n + 2 elétrons π | `smiles_detect_aromaticity()` | Benzeno: 6π |
| **Quiralidade** | 4 grupos diferentes | `@` / `@@`, `atoms[i].stereochemistry` | `C[C@H](O)CC` |
| **Número de anéis** | R = E - V + C | `graph->ring_count` | Naftaleno: R = 2 |
| **URFs** | famílias de ciclos relevantes | `smiles_urf_count()` | Biciclo[2.2.2]octano: 3 |
| **Lipinski MW** | ≤ 500 Da | `LipinskiResult.mw` | Aspirina: 180 Da |
| **Lipinski LogP** | ≤ 5 | `smiles_calculate_logp()` | Etanol: -0,31 (exp.) |
| **Lipinski HBD** | ≤ 5 | `smiles_count_hbd()` | Aspirina: 1 |
| **Lipinski HBA** | ≤ 10 | `smiles_count_hba()` | Aspirina: 4 |
| **TPSA** | ≤ 140 Ų | `smiles_calculate_tpsa()` | Cafeína: 58,4 Ų (PubChem) |
| **Ligação de halogênio** | R-X···Y quase linear | não implementado | CF₃I···NH₃ |

---

## Bibliografia Recomendada

### Livros

1. **Química Orgânica**
   - Solomons & Fryhle - *Organic Chemistry*
   - McMurry - *Organic Chemistry*

2. **Quimioinformática**
   - Leach & Gillet - *An Introduction to Chemoinformatics*
   - Gasteiger & Engel (eds.) - *Chemoinformatics: A Textbook*

3. **Grafos em Química**
   - Trinajstić - *Chemical Graph Theory*

### Artigos Fundamentais

1. Weininger (1988) - "SMILES, a chemical language and information system", *J. Chem. Inf. Comput. Sci.* 28:31-36
2. OpenSMILES Specification - http://opensmiles.org/
3. Lipinski et al. (1997) - "Experimental and computational approaches to estimate solubility and permeability in drug discovery and development settings", *Adv. Drug Deliv. Rev.* 23:3-25
4. Veber et al. (2002) - "Molecular properties that influence the oral bioavailability of drug candidates", *J. Med. Chem.* 45:2615-2623
5. Wildman & Crippen (1999) - "Prediction of physicochemical parameters by atomic contributions", *J. Chem. Inf. Comput. Sci.* 39:868-873
6. Ertl, Rohde & Selzer (2000) - "Fast calculation of molecular polar surface area as a sum of fragment-based contributions", *J. Med. Chem.* 43:3714-3717
7. Vismara (1997) - "Union of all the minimum cycle bases of a graph", *Electron. J. Combin.* 4:R9
8. Kolodzik, Urbaczek & Rarey (2012) - "Unique Ring Families: a chemically meaningful description of molecular ring topologies", *J. Chem. Inf. Model.* 52:2013-2021
9. Flachsenberg et al. (2017) - "RingDecomposerLib: an open-source implementation of Unique Ring Families and other cycle bases", *J. Chem. Inf. Model.* 57:122-126

### Recursos Online

- LibreTexts Chemistry - Aromatic Compounds
- ChEMBL Database - https://www.ebi.ac.uk/chembl/

---

## Checklist de Conhecimento

Ao final dos estudos, você deve conseguir responder:

### Ligações Químicas
- [ ] O que é um carbono sp³, sp² e sp?
- [ ] Qual a diferença entre ligação σ e π?
- [ ] Por que a ligação dupla impede a rotação?

### Estrutura Molecular
- [ ] Como calcular a valência de um átomo?
- [ ] O que é carga formal e como calculá-la?
- [ ] Qual a diferença entre geometria tetraédrica e piramidal?

### Aromaticidade
- [ ] Como contar os elétrons π de um anel aromático?
- [ ] Por que o benzeno (6π) é aromático e o ciclobutadieno (4π) não é?
- [ ] Qual a diferença entre o nitrogênio do pirrol e o da piridina?

### Estereoquímica
- [ ] O que é um centro estereogênico e como identificá-lo?
- [ ] Qual a diferença entre enantiômeros e diastereoisômeros?
- [ ] Como aplicar as regras CIP para determinar R/S?

### Quimioinformática
- [ ] Como o SMILES representa uma ligação dupla?
- [ ] O que é SMILES canônico?
- [ ] Por que o SSSR não é único, e o que as URFs resolvem?

### Propriedades Farmacológicas
- [ ] Quais são os quatro critérios de Lipinski?
- [ ] Por que TPSA ≤ 140 Ų indica boa absorção oral?
- [ ] O que significa LogP = 2,5?

### Ligações Não Covalentes
- [ ] Qual a diferença entre ligação de hidrogênio e ligação de halogênio?
- [ ] O que é o buraco σ?
- [ ] Por que o iodo forma ligações de halogênio mais fortes que o cloro?

---

## Próximas Etapas

1. **Exercícios práticos:** trabalhe com moléculas reais do ChEMBL.
2. **Código:** implemente funções de análise sobre a API da libsml.
3. **Validação:** compare os resultados com outras ferramentas de quimioinformática.

---

**Última atualização:** outubro de 2026
**Autor:** Caio Damasceno Alves
**Licença:** MIT
