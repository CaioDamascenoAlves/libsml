# Percepção de Anéis Correta: SSSR, Ciclos Relevantes e Unique Ring Families — Design

**Data:** 2026-10-11
**Autor da decisão:** Caio Damasceno Alves (mantenedor)
**Status:** aprovado em conversa, seção por seção (2026-10-11); aguardando revisão do texto escrito.

## 1. Problema

`smiles_detect_rings` (`include/smiles.h`, ~1660–1919) **não calcula SSSR**. Ele monta uma árvore DFS e cria um ciclo por aresta de retorno: isso é uma *base fundamental de ciclos*, não uma *base mínima*. O resultado depende da ordem dos átomos no SMILES:

| Entrada | Tamanhos obtidos | Correto |
|---|---|---|
| `c1ccc2ccccc2c1` (naftaleno) | 6, 10 | 6, 6 |
| `c1ccc2c(c1)cccc2` (naftaleno) | 6, 6 | 6, 6 |
| `c1ccc2cc3ccccc3cc2c1` (antraceno) | 6, 10, 14 | 6, 6, 6 |
| `C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1` (C34) | 0 anéis | 34 |

Defeitos adicionais no mesmo código:

1. Anéis com mais de 32 átomos são descartados silenciosamente (`MAX_RING_SIZE = 32`) e há teto de 32 anéis (`MAX_RINGS = 32`).
2. `ring_pool` vaza quando nenhum anel é registrado (`smiles_graph_free` só o libera se `ring_atoms != NULL`).
3. A DFS é recursiva com profundidade igual ao número de átomos: estouro de pilha possível em cadeias longas (polímeros).
4. O comentário da linha ~1829 afirma "(E-V+1) fundamental cycles = SSSR", o que é falso.

Pré-condição violada a montante: o parser aceita SMILES que geram **multigrafos**, proibidos pelo OpenSMILES — `C11` (laço), `C12CC12` e `C1=C1` (ligação duplicada). `C1=C1` também dispara o vazamento (2).

**Impacto medido (ChEMBL 36, 2.854.815 moléculas, oráculo independente Horton + GF(2), 2026-10-11):** de 2.826.847 moléculas com anéis, **1.406.241 têm tamanhos de anel errados** e **6.399 têm contagem errada** (≈ 50%). Indol sai como {6, 9}; esteroides com anéis de 10–22 átomos.

Consumidores afetados: aromaticidade (Hückel com contagem de elétrons π dependente do tamanho do anel), `smiles_properties.h` (via `is_aromatic`), features do GNN (`gnn/training/extract_features.c`: "está em anel", "menor anel"), o binding Python, a linha "+ Percepção de anéis (SSSR)" do paper SBC e a tese (`algorithms_catalog.tex:123` afirma um algoritmo de Hanser que não existe no código).

## 2. Objetivo e contrato

**Contrato (decisão B + opção 1, aprovadas):**

1. `ring_count`, `ring_sizes`, `ring_atoms` passam a conter **uma base mínima de ciclos (SSSR) correta**, com cada anel como **ciclo ordenado** (átomos consecutivos ligados), escolhida de forma **determinística e independente da ordem de entrada** até onde o refinamento de ranks distingue os átomos (seção 5.4). Compatível com a API atual.
2. A biblioteca passa a expor as **Unique Ring Families (URFs)** (Kolodzik, Urbaczek & Rarey, 2012): partição única e invariante dos ciclos relevantes, e a partir dela o **menor anel por átomo/ligação** (exato e invariante).
3. Consumidores que exigem invariância (aromaticidade, menor anel, features) migram para URFs/ciclos relevantes. A SSSR nunca é usada como invariante.

**Critérios de sucesso:**

- 0 divergências contra a RingDecomposerLib (via RDKit `FindRingFamilies`) no ChEMBL 36 completo em: ν, número de URFs, número de ciclos relevantes, conjuntos de átomos e de ligações de cada URF, multiconjunto de tamanhos da SSSR.
- Invariância por permutação de átomos (seção 8.2).
- Nenhum limite fixo de tamanho; nenhum vazamento; nenhuma recursão proporcional ao tamanho da molécula.
- `make test` e `make memcheck` verdes no CI (gcc, clang).

**Fora do escopo** (documentado em ROADMAP/CHANGELOG):

- Modelo de aromaticidade que remove aromaticidade da entrada (ex.: `c1ccc1` continua aromático, pois a política atual nunca remove a marcação do SMILES).
- Aromaticidade de sistemas fundidos por contagem conjunta de elétrons (continua por anel).
- Retreino do GNN (pausado); apenas registrar que as features mudam.
- Remoção do código morto `state.current_valence` / `MAX_VALENCE*` no parser.
- Medição de desempenho (só com a máquina ociosa; ver seção 9).

## 3. Fundamentação (verificada)

Revisão sistemática feita em 2026-10-11 (Crossref para DOIs; leitura do código-fonte da RingDecomposerLib, RDKit, Open Babel e da documentação do CDK). Conclusões:

- Nada substituiu URFs desde 2012. A arquitetura escolhida (poda → componentes biconexos → Vismara → URFs) é a da RingDecomposerLib (Flachsenberg et al., 2017) e do CDK (May & Steinbeck, 2014).
- O RDKit 2026.09.1 trocou o algoritmo legado de SSSR pela RingDecomposerLib (PR #9105, issue #9064), porque o legado perdia anéis, afetando aromaticidade e canonicalização. **O `GetSSSR` legado do RDKit (≤ 2025.09) é inválido como oráculo**: em [5]prismano devolve 5 anéis com ν = 6.
- A SSSR não é única (cubano: quaisquer 5 das 6 faces); só o multiconjunto de tamanhos é invariante (Berger et al., 2004; OpenEye, "SSSR considered harmful").
- O menor ciclo que passa por um vértice/aresta é sempre relevante; logo "menor anel" calculado a partir dos ciclos relevantes é exato e invariante.
- O número de ciclos relevantes pode ser exponencial (PubChem CID 53389303: > 10⁶); o número de famílias é polinomial (≤ 2m² + νn, Vismara 1997, Lema 3).

Referências (DOIs verificados no Crossref, salvo indicação):

- KOLODZIK, A.; URBACZEK, S.; RAREY, M. Unique ring families: a chemically meaningful description of molecular ring topologies. *J. Chem. Inf. Model.*, v. 52, n. 8, p. 2013–2021, 2012. DOI 10.1021/ci200629w.
- FLACHSENBERG, F.; ANDRESEN, N.; RAREY, M. RingDecomposerLib: an open-source implementation of unique ring families and other cycle bases. *J. Chem. Inf. Model.*, v. 57, n. 2, p. 122–126, 2017. DOI 10.1021/acs.jcim.6b00736.
- VISMARA, P. Union of all the minimum cycle bases of a graph. *Electron. J. Combin.*, v. 4, n. 1, R9, 1997. DOI 10.37236/1294.
- HORTON, J. D. A polynomial-time algorithm to find the shortest cycle basis of a graph. *SIAM J. Comput.*, v. 16, n. 2, p. 358–366, 1987. DOI 10.1137/0216026.
- BERGER, F. et al. Counterexamples in chemical ring perception. *J. Chem. Inf. Comput. Sci.*, v. 44, n. 2, p. 323–331, 2004. DOI 10.1021/ci030405d.
- GLEISS, P. M.; LEYDOLD, J.; STADLER, P. F. Interchangeability of relevant cycles in graphs. *Electron. J. Combin.*, v. 7, R16, 2000. DOI 10.37236/1494.
- MAY, J. W.; STEINBECK, C. Efficient ring perception for the Chemistry Development Kit. *J. Cheminform.*, v. 6, art. 3, 2014. DOI 10.1186/1758-2946-6-3.
- KAVITHA, T. et al. Cycle bases in graphs: characterization, algorithms, complexity, and applications. *Comput. Sci. Rev.*, v. 3, n. 4, p. 199–243, 2009. DOI 10.1016/j.cosrev.2009.08.001.
- HOPCROFT, J.; TARJAN, R. Algorithm 447: efficient algorithms for graph manipulation. *Commun. ACM*, v. 16, n. 6, p. 372–378, 1973. DOI 10.1145/362248.362272. [DOI não verificado no Crossref]
- RDKIT. Release_2026.09.1 release notes; PR #9105, #9209; issue #9064. https://github.com/rdkit/rdkit.

## 4. Estruturas de dados e API pública

### 4.1 `SmilesGraph`

Um único campo novo, **anexado ao fim da struct** (o espelho ctypes em `bindings/python/sml.py` ganha um `c_void_p` no fim):

```c
    struct SmilesRingInfo* ring_info;  /* URFs and ring membership; NULL = no rings or not computed */
```

`ring_count/ring_sizes/ring_atoms/ring_pool` permanecem, com nova semântica (SSSR correta, ciclos ordenados). `smiles_graph_free` libera `ring_pool`, `ring_sizes`, `ring_atoms` e `ring_info` **incondicionalmente** (corrige o vazamento).

### 4.2 `SmilesRingInfo`

Declarada em `smiles.h`, documentada como "leia pelas funções de acesso; o layout pode mudar". Um único bloco de memória (um `malloc`), liberado por `smiles_graph_free`.

```c
typedef struct SmilesRingInfo {
    int num_urfs;
    int* urf_size;        /* [num_urfs] ring size of every cycle in the URF */
    int* urf_atom_ptr;    /* [num_urfs + 1] CSR offsets into urf_atoms */
    int* urf_atoms;       /* atoms of each URF, ascending */
    int* urf_bond_ptr;    /* [num_urfs + 1] CSR offsets into urf_bonds */
    int* urf_bonds;       /* CSR edge index e of each bond (direction u < v), ascending */
    double* urf_rc_count; /* [num_urfs] number of relevant cycles; INFINITY if not representable */
    int* atom_urf_ptr;    /* [num_atoms + 1] inverse CSR: URFs containing each atom */
    int* atom_urfs;       /* URF ids per atom, ascending */
    int* atom_min_ring;   /* [num_atoms] smallest relevant cycle through the atom; 0 = acyclic */
    int* edge_min_ring;   /* [num_edges] same per CSR edge (both directions equal); 0 = bridge */
    /* Relevant cycle families, kept for on-demand cycle enumeration */
    int num_rcfs;
    int* rcf_urf;         /* [num_rcfs] owning URF */
    int* rcf_desc;        /* [num_rcfs * 5] root r, p, q, x (x = -1 for odd families), length */
    int* atom_comp;       /* [num_atoms] biconnected ring-system id, -1 if acyclic */
    int* atom_pi;         /* [num_atoms] Vismara order rank inside its ring system */
    bool aromaticity_approximate; /* set by smiles_detect_aromaticity when a URF exceeded the cycle cap */
} SmilesRingInfo;
```

Ligação = índice CSR `e` da direção `u < v` (sem novo conceito de "id de ligação").

### 4.3 Funções (todas com Doxygen e complexidade)

```c
int    smiles_urf_count(const SmilesGraph* g);                                  /* O(1); 0 if none */
int    smiles_urf_size(const SmilesGraph* g, int urf);                          /* O(1); -1 invalid */
int    smiles_urf_atoms(const SmilesGraph* g, int urf, const int** atoms);      /* O(1); count or -1 */
int    smiles_urf_bonds(const SmilesGraph* g, int urf, const int** edges);      /* O(1); count or -1 */
double smiles_urf_cycle_count(const SmilesGraph* g, int urf);                   /* O(1); -1.0 invalid */
int    smiles_atom_urfs(const SmilesGraph* g, int atom, const int** urfs);      /* O(1); count or -1 */
int    smiles_atom_smallest_ring(const SmilesGraph* g, int atom);               /* O(1); 0 acyclic, -1 invalid */
int    smiles_bond_smallest_ring(const SmilesGraph* g, int u, int v);           /* O(deg u); 0 bridge, -1 not bonded */
bool   smiles_aromaticity_is_approximate(const SmilesGraph* g);                 /* O(1); see section 7 */

typedef bool (*SmilesCycleCallback)(const int* atoms, int size, void* ctx);    /* return false to stop */
int    smiles_urf_enumerate_cycles(const SmilesGraph* g, int urf, int max_cycles,
                                   SmilesCycleCallback cb, void* ctx);
       /* Calls cb once per relevant cycle of the URF (ordered atoms). Returns the number of
        * cycles delivered; -1 if max_cycles was reached before exhausting the URF or on
        * invalid input. Recomputes shortest paths of the family's ring system on demand. */
```

Todas aceitam `g == NULL` ou `g->ring_info == NULL` (retornam 0 ou o valor de "inválido" indicado), sem crash.

## 5. Pipeline de cálculo (`smiles_detect_rings`)

### 5.1 Pré-condição e atalho acíclico

1. Liberar dados de anéis anteriores (idempotente).
2. Verificar que o grafo é simples (sem laço, sem aresta repetida). Se não for, retornar `false` sem calcular (defesa em profundidade; o parser já rejeita — seção 6.1).
3. Calcular ν = E − V + C. Se ν = 0: `ring_count = 0`, `ring_info = NULL`, retornar `true` **sem alocar nada**.

### 5.2 Ligações de anel e sistemas de anéis

DFS **iterativa** (pilha explícita, O(V+E)) com *low-link* de Tarjan para pontes e componentes biconexos. Cada componente biconexo com ao menos um ciclo é um *sistema de anéis* (átomo spiro pertence a dois). Arestas-ponte recebem `edge_min_ring = 0`.

### 5.3 Por sistema de anéis (νᵦ = Eᵦ − Vᵦ + 1)

**νᵦ = 1 (caminho trivial):** o sistema é um ciclo. Uma URF, uma família, um ciclo relevante (`urf_rc_count = 1`), anel da SSSR = o ciclo percorrido em ordem. `atom/edge_min_ring = Vᵦ` para seus átomos/arestas.

**νᵦ ≥ 2 (Vismara + URF), com índices locais 0..nᵦ−1:**

1. **Ordem π** por (grau no sistema, rank WL da seção 5.4, índice).
2. **Vᵣ por raiz r**, em duas BFS: uma restrita a vértices ≺ r, outra irrestrita; v ∈ Vᵣ sse v ≺ r e a distância restrita é igual à verdadeira. (Fonte reconhecida de bugs; coberta pelos testes de regressão da RingDecomposerLib.)
3. **Famílias ímpares** (r, y, z): y, z ∈ Vᵣ adjacentes, d(r,y) = d(r,z), z ≺ y, caminhos P(r,y) e P(r,z) disjuntos exceto em r; comprimento 2d+1.
4. **Famílias pares** (r, p, y, q): y ∈ Vᵣ; p, q vizinhos de y com d(r,p) = d(r,q) = d(r,y) − 1, caminhos disjuntos exceto em r; comprimento 2d+2.
5. **Protótipo** de cada família = ciclo dos caminhos predecessores armazenados, como bitset de arestas em palavras `uint64_t` (W = ⌈Eᵦ/64⌉; tipicamente 1–2 palavras).
6. **Relevância:** famílias ordenadas por comprimento; eliminação gaussiana em GF(2) mantendo B< (base de comprimentos estritamente menores) e B= (mesmo comprimento). Protótipo reduzido a zero por B< ⇒ família não relevante.
7. **Relação URF** entre famílias relevantes C, C′ de mesmo comprimento: (i) |C| = |C′|; (ii) C ⊕ C′ ∈ span(ciclos de comprimento < |C|) — testado comparando as reduções por B<; (iii) compartilham ao menos uma aresta — testado sobre a **união de todas as arestas de cada família** (percorrendo o DAG de caminhos mínimos), não só sobre os protótipos. Fecho transitivo por union-find ⇒ URFs.
8. **Contagem de ciclos relevantes** por família = (nº de caminhos mínimos r→p) × (nº r→q) (pares) ou (r→y) × (r→z) (ímpares), em `double` com saturação para `INFINITY`; URF = soma das suas famílias.
9. **Menor anel:** para cada família relevante, todo átomo/aresta da sua união recebe `min(atual, comprimento)`.

### 5.4 Ranks canônicos (refinamento Weisfeiler–Lehman em inteiros) — decisão A

Calculados apenas se algum sistema tiver νᵦ ≥ 2. Cor inicial por átomo = rank de (tipo atômico, carga, isótopo, aromaticidade de entrada, grau, H explícitos). Iteração: nova cor = rank de (cor, multiconjunto ordenado de pares (tipo de ligação, cor do vizinho)), sobre o grafo inteiro (substituintes ajudam a distinguir). Para quando o número de classes não cresce. Somente aritmética inteira e ordenação: determinístico em qualquer plataforma. **Não** se usa PageRank (ponto flutuante; poder de distinção ≤ WL; ignora rótulos químicos; está no módulo opcional).

Garantia documentada: a SSSR independe da ordem de entrada exceto entre átomos que o refinamento WL não separa — tipicamente equivalentes por simetria, caso em que qualquer escolha é equivalente por automorfismo; nos raros grafos em que WL falha sem simetria, o índice desempata.

### 5.5 Seleção da SSSR

Gulosa sobre os protótipos das famílias relevantes, ordenados por (comprimento, chave canônica), aceitando cada um independente dos já aceitos (eliminação GF(2)) até νᵦ por sistema. Correta por argumento de matroide: os protótipos relevantes contêm uma base mínima (Vismara, 1997). Chave canônica = (multiconjunto ordenado dos ranks WL dos átomos do ciclo; lista ordenada de pares de ranks das arestas; bitset em ordem de índice como último desempate). Saída em `ring_atoms` como ciclo ordenado, começando no átomo de menor (rank WL, índice) e seguindo para o vizinho de menor (rank, índice).

### 5.6 Memória e complexidade

- Área de trabalho alocada uma vez por chamada, dimensionada pelo maior sistema de anéis e reutilizada entre sistemas; matrizes densas nᵦ × nᵦ (distâncias, contagem de caminhos, alcançabilidade). Sistema com 2.000 átomos de anel ≈ dezenas de MB: aceitável e documentado.
- Polinomial: O(Eᵦ·Vᵦ) BFS por sistema mais eliminação sobre ≤ 2m² + νn famílias. Moléculas sem anel não pagam nada além do cálculo de ν.

## 6. Tratamento de erros e limites

### 6.1 Parser rejeita multigrafos

Novos códigos em `SmilesError` (faixa sintática): `SMILES_ERR_DUPLICATE_BOND = 205` (mesmo par ligado duas vezes: `C12CC12`, `C1=C1`) e `SMILES_ERR_SELF_BOND = 206` (fechamento de anel no próprio átomo: `C11`), com mensagens em todos os idiomas de `smiles_i18n.h`. Mudança de comportamento para entradas inválidas — registrar no CHANGELOG e contar ocorrências no ChEMBL (esperado: 0).

### 6.2 Falha de alocação

Toda alocação verificada. Em falha, `smiles_detect_rings` libera o que alocou, deixa `ring_count = 0`, `ring_info = NULL` e retorna `false`. Nunca estado parcial, nunca vazamento.

### 6.3 Limites

- Nenhum limite fixo de tamanho de anel, número de anéis ou tamanho de sistema.
- `urf_rc_count` satura em `INFINITY`.
- Ciclos relevantes nunca são enumerados no cálculo principal; só por `smiles_urf_enumerate_cycles`, com `max_cycles` explícito.

## 7. Migração dos consumidores

1. **Aromaticidade (`smiles_detect_aromaticity`):** Hückel aplicado aos **ciclos relevantes** de cada URF com tamanho ≤ 24 (limite do RDKit), enumerados com teto de 1.000 por URF; acima do teto, usa os protótipos das famílias da URF e marca o grafo como "aromaticidade aproximada" (flag consultável por `smiles_aromaticity_is_approximate(g)`). Política mantida: nunca remove a aromaticidade da entrada. `count_pi_electrons_in_ring` passa a receber tamanhos corretos (ex.: N do pirrol em anel de 5).
2. **`smiles_properties.h`:** sem leitura direta de anéis; TPSA/LogP/hibridização mudam só onde `is_aromatic` mudar.
3. **Binding Python (`bindings/python/sml.py`):** campo `ring_info` (`c_void_p`) no fim de `_SmilesGraph`; `rings` continua a SSSR; novos `ring_families()` (lista de dicts: size, atoms, bonds, cycle_count) e `smallest_ring(atom)`. `libsml_shim.c` já compila todo o core.
4. **GNN (`gnn/training/extract_features.c`):** `is_in_ring` e `smallest_ring_size` passam a usar `smiles_atom_smallest_ring`. Valores das features mudam; modelos treinados ficam desatualizados — registrar (sem retreino agora).
5. **Documentação acadêmica:** tese (`algorithms_catalog.tex:123`) descreve o algoritmo real; paper SBC marca a linha de SSSR como "pendente de nova medição" até medir; CHANGELOG documenta correção e mudança de comportamento.

## 8. Estratégia de testes e aceite

TDD: cada unidade com teste escrito e visto falhando antes do código.

### 8.1 Unitários em C (`make test`, `make memcheck`)

- Gabaritos (ν; tamanhos SSSR; nº ciclos relevantes; nº URFs), calculados com RingDecomposerLib via RDKit 2025.09.3 `FindRingFamilies`:

| Molécula | SMILES | ν | SSSR | RC | URF |
|---|---|---|---|---|---|
| naftaleno | `c1ccc2ccccc2c1` | 2 | 6,6 | 2 | 2 |
| antraceno | `c1ccc2cc3ccccc3cc2c1` | 3 | 6,6,6 | 3 | 3 |
| biciclo[2.2.2]octano | `C1CC2CCC1CC2` | 2 | 6,6 | 3 | 3 |
| adamantano | `C1C2CC3CC1CC(C2)C3` | 3 | 6,6,6 | 4 | 4 |
| twistano | `C1CC2CC3CC1C2CC3` | 3 | 5,6,6 | 4 | 4 |
| cubano | `C12C3C4C1C5C2C3C45` | 5 | 4,4,4,4,4 | 6 | 6 |
| [3]prismano | `C12C3C1C4C2C34` | 4 | 3,3,4,4 | 5 | 5 |
| [5]prismano | `C12C3C4C5C1C6C2C3C4C56` | 6 | 4,4,4,4,4,5 | 7 | 7 |
| porfina | `C1=CC2=NC1=CC3=CC=C(N3)C=C4C=CC(=N4)C=C5C=CC(=C2)N5` | 5 | 5,5,5,5,16 | 5 | 5 |
| [2.2.2]criptando | `C1COCCOCCN2CCOCCOCCN1CCOCCOCC2` | 2 | 18,18 | 3 | 3 |
| [2.2]paraciclofano | `C1Cc2ccc(cc2)CCc2ccc1cc2` | 3 | 6,6,12 | 6 | 3 |
| RDKit #9064 | `c1ccc2c(c1)C3CC3C4CC5CC4CC25` | 5 | 3,5,5,6,8 | 6 | 5 |
| K4 | `C12C3C1C23` | 3 | 3,3,3 | 4 | 4 |
| espiro[4.5]decano | `C1CCC2(C1)CCCCC2` | 2 | 5,6 | 2 | 2 |
| macrociclo C34 | `C1CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC1` | 1 | 34 | 1 | 1 |

  Reconfirmado em 2026-10-11: RC e URF com RDKit 2025.09.3 `FindRingFamilies` (RingDecomposerLib) para todas as linhas; tamanhos da SSSR com o oráculo Horton + GF(2) e, para RDKit #9064, por força bruta (todos os 21 ciclos simples). Errata: a revisão havia indicado SSSR 3,5,5,6,6 para RDKit #9064; o correto é 3,5,5,6,8.
- C60 (PubChem CID 123591; ν 31, RC 32, URF 32, SSSR 12×5 + 19×6) e dodecaedrano (CID 123218; ν 11, RC 12, URF 12, SSSR 11×5) como teste de escala.
- Os 28 grafos de regressão `test/*.dimacs` da RingDecomposerLib (BSD-3, com atribuição em `NOTICE`), convertidos para testes em C.
- `smiles_atom_smallest_ring`, `smiles_bond_smallest_ring`, `smiles_atom_urfs`, `smiles_urf_enumerate_cycles` (incluindo o retorno −1 ao atingir `max_cycles`).
- Rejeição de `C11`, `C12CC12`, `C1=C1` com os códigos da seção 6.1.
- Polímero linear de 100.000 átomos (sem estouro de pilha) e acíclicos (`ring_info == NULL`, nenhuma alocação).
- API com `NULL`, índices inválidos, grafo sem anéis.
- `test_sssr_fused` entra no `make test` e no `MEMCHECK_TESTS`.

### 8.2 Invariância por permutação

Para cada gabarito e para uma amostra fixa (semente registrada) de 10.000 moléculas do ChEMBL: 20 permutações aleatórias dos átomos (geradas reescrevendo o grafo, não o SMILES) devem produzir iguais: conjuntos de URFs (como conjuntos de conjuntos de átomos/ligações), número de ciclos relevantes, `atom_min_ring` mapeado, multiconjunto de tamanhos da SSSR.

### 8.3 Memória

`make memcheck` com todas as suítes novas; teste de injeção de falha de alocação (wrapper de `malloc` controlado por contador) percorrendo cada ponto de alocação de `smiles_detect_rings`, verificando retorno `false`, estado limpo e zero vazamento.

### 8.4 Oráculo no ChEMBL completo

`benchmarks/ring_oracle_vs_rdl.py` (somente teste; nunca chamado pela biblioteca; RDKit com `FindRingFamilies` — **nunca** `GetSSSR`/`GetSymmSSSR` legados). Compara por molécula: ν, nº URFs, nº ciclos relevantes, conjuntos de átomos e de ligações por URF (como conjuntos de conjuntos), multiconjunto de tamanhos SSSR. **Aceite: 0 divergências**, excluídas apenas moléculas que o RDKit não consegue ler (contadas e reportadas). Mapeamento de átomos: libsml e RDKit numeram átomos pesados na ordem do SMILES; a correspondência é verificada por elemento antes da comparação e divergência de numeração invalida a molécula (reportada à parte).

### 8.5 Regressão química

No ChEMBL completo, antes/depois: átomos aromáticos (comparados também ao RDKit) e TPSA. Diferenças aceitas apenas se explicáveis como correção (ex.: anel de 5 antes visto como 9); relatório em `benchmarks/results/`.

### 8.6 Desempenho

Somente com a máquina ociosa (harness canônico, `benchmarks/CANONICAL_RESULTS.md`): níveis `0x03` e `0x07` em 1 e 12 threads. Até lá, README/paper marcam a linha de SSSR como pendente de nova medição.

## 9. Riscos

- **Desempenho do nível de anéis cai** (≈ metade das moléculas com anel passa pelo caminho exato). Mitigação: caminho trivial νᵦ = 1, bitsets em 1–2 palavras, área de trabalho reutilizada; medir antes de publicar números.
- **Mudança de saída** em aromaticidade/TPSA/features: é o objetivo (correção), mas exige o relatório 8.5 e nota no CHANGELOG.
- **Valores da tabela 8.1** vindos de execução da revisão: reconfirmados pelo oráculo antes de virar assert.
- **ABI**: binários compilados contra o `SmilesGraph` antigo não são compatíveis (campo novo); header-only, então recompilar basta — registrar no CHANGELOG.

## 10. Erratas / desvios registrados (2026-10-12)

Registro dos pontos em que a implementação (Tarefas 1–11) difere do texto acima. O texto original é mantido como histórico.

- **Retorno de `smiles_urf_enumerate_cycles`:** devolve o número de ciclos entregues, `-1` quando o teto é atingido e **`-2`** (não `-1`) para entrada inválida ou falta de memória.
- **Grafos de regressão da RingDecomposerLib:** são **26** (não 28), atribuídos em `tests/data/rdl/LICENSE` e `tests/data/rdl/README.md` e no arquivo `NOTICE`.
- **Estrutura `SmilesRingInfo`:** usa `num_systems`, `sys_edge_ptr`, `sys_edges` e `atom_rank`, e um descritor `rcf_desc` de 6 inteiros, em vez de `atom_comp` e `atom_pi`.
- **Tamanho máximo de anel aromático:** `SMILES_AROMATIC_MAX_RING` é **8**; `is_ring_aromatic` rejeita anéis maiores que 8 (e não o limite de 24 citado na seção 7).
- **Pré-condição sp2 na aromaticidade (decisão da Tarefa 11):** um anel candidato de Hückel exige átomos capazes de sp2 e não aromáticos na entrada. Um carbono precisa de ligação dupla com um vizinho de anel no ciclo; ligação dupla exocíclica contribui com 0 elétrons pi; carbono saturado desqualifica o anel; heteroátomos mantêm a regra do par isolado (ligação dupla no anel conta 1; 4 ou mais vizinhos desqualificam). Isso corrigiu um defeito preexistente que o SSSR incorreto anterior ocultava. A aromaticidade da entrada continua nunca sendo removida (`c1ccc1` permanece aromático); `C1:C:C:C:C:C1` deixou de ser percebido como aromático (RDKit: aromático), registrado como problema conhecido.
- **Refinamento de Weisfeiler–Lehman:** uma ligação SIMPLES entre dois átomos aromáticos na entrada é tratada como AROMÁTICA (peculiaridade do parser, que tipifica como simples a ligação logo após o dígito de fechamento de anel).
