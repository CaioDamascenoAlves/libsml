# Limitações Conhecidas - libsml

> Última atualização: 13 de outubro de 2026 (v0.1.0)
> **Cobertura**: 2.854.815/2.854.815 (100,0%) moléculas do ChEMBL 36 analisadas com sucesso
> Esta página documenta o escopo e as limitações atuais da `libsml`. Números de desempenho e correção vêm de [`benchmarks/CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md); a lista de problemas conhecidos acompanha o [`CHANGELOG.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/CHANGELOG.md).

---

## Escopo Deliberadamente Restrito

`libsml` não pretende substituir RDKit ou OpenBabel. Seu escopo deliberadamente restrito—**parsing rápido de SMILES em grafos moleculares CSR, com validação química graduada**—permite otimizações difíceis de aplicar em toolkits de propósito geral. A filosofia do projeto é "fazer uma coisa e fazê-la bem": converter SMILES em grafos moleculares com validação química.

---

## Estado Atual (dados medidos)

### Cobertura e correção

- **ChEMBL 36**: 2.854.815/2.854.815 moléculas (100,0%) analisadas em todos os níveis de validação. Todos os 38 símbolos de átomos entre colchetes presentes no dataset são reconhecidos.
- **Concordância estrutural com o RDKit**: em 107.819 moléculas (Tox21 + 100.000 primeiras do ChEMBL) analisadas pelos dois toolkits, a contagem de átomos pesados e de ligações coincide em 100,0000% dos casos. Outras 12 moléculas são aceitas pela `libsml` e rejeitadas pela sanitização do RDKit (por exemplo, carbono pentavalente).
- **Percepção de anéis**: base mínima de ciclos (SSSR), Relevant Cycles e Unique Ring Families, com 0 divergências em relação ao RingDecomposerLib nas 2.854.815 moléculas do ChEMBL 36.
- **Aromaticidade**: 99,84% de concordância de átomos aromáticos com o RDKit no ChEMBL 36.

### Desempenho

Parse → grafo CSR no ChEMBL 2,85M (AMD Ryzen 5 5500U):

| Nível de validação | 1 thread | 12 threads |
|--------------------|----------|------------|
| Sintático (`0x00`) | 0,83M mol/s | 5,04M mol/s |
| + Valência (`0x01`, padrão) | 0,63M mol/s | 3,77M mol/s |
| Completo (`0x07`) † | 0,42M mol/s | 2,70M mol/s |

Em relação ao RDKit 2025.09.3 (Tox21, 1 thread), a `libsml` é ~19× mais rápida no parsing sintático (`sanitize=False`), ~15× no nível padrão com valência e ~59× no pipeline completo (`sanitize=True`) †. Em relação ao OpenBabel 3.1.0 (`readstring`), o pipeline completo é ~22× mais rápido †.

O cálculo de descritores (LogP + TPSA + massa molecular, `smiles_properties.h`) sobre grafos já analisados atinge 1,434M mol/s em 1 thread e 3,645M mol/s em 12 threads.

† Provisório: medido com a percepção de anéis anterior, que não calculava uma SSSR verdadeira. Será medido novamente após a correção da percepção de anéis.

### Validação de propriedades (r² vs RDKit)

Conjunto de validação de 38 moléculas, medido em 10 de dezembro de 2025, antes da reescrita da percepção de anéis ([`benchmarks/results/statistics_summary.json`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/results/statistics_summary.json)):

| Propriedade | r² | RMSE |
|-------------|-----|------|
| **TPSA** | 0,9985 | 0,82 Ų |
| **H-Bond Acceptors** | 0,92 | 0,43 |
| **H-Bond Donors** | 0,90 | 0,28 |
| **Massa molecular** | 0,93 | 18,4 Da |
| **LogP** | 0,75 | 0,97 |

---

## Limitações Conhecidas

### 1. Problemas abertos (v0.1.0)

| Problema | Impacto |
|----------|---------|
| **Aromaticidade da entrada** | A aromaticidade escrita no SMILES nunca é removida (por exemplo, `c1ccc1`, antiaromático, permanece aromático). |
| **`C1:C:C:C:C:C1`** | Ligações aromáticas explícitas entre carbonos alifáticos não são mais percebidas como aromáticas (o RDKit as considera aromáticas). |
| **NH/S alifáticos em anéis de 6** | São contados pela regra da piridina; uma ligação C=C exocíclica contribui com 0 elétrons π (1.751 moléculas do ChEMBL diferem do RDKit). |
| **Ligação após dígito de fechamento de anel** | Entre átomos aromáticos, é tipada como simples; um símbolo de ligação escrito só no dígito de fechamento é descartado (`C1CCC=1` fica sem ligação dupla). A aromaticidade depende da forma de escrita em cerca de 0,15% das moléculas. |
| **Códigos de erro** | `smiles_parse` retorna `NULL` sem expor o código de erro correspondente. |
| **TPSA** | O TPSA de um N amida não aromático em sistemas fundidos difere do RDKit. |

### 2. Validação de valência permissiva

A validação de valência padrão é deliberadamente permissiva para favorecer o throughput: aceita algumas estruturas que o RDKit rejeita na sanitização. Aplicações que exigem valência estrita devem tratar isso explicitamente.

### 3. Precisão de Propriedades Moleculares

**LogP (r²=0,75)**: o modelo atual é uma regressão linear por contagem de elementos (C, N, O, S, P), e não as 68 classes atômicas do algoritmo original de Wildman-Crippen; halogênios ainda não são contados.
- **Causa**: simplificação (todos os carbonos têm a mesma contribuição, sem distinguir aromático de alifático)
- **Melhoria possível**: tipos atômicos contextuais (C aromático vs alifático, N/O por vizinhança)

### 4. Outras limitações

- **Canonicalização** (Morgan, `smiles_algorithms.h`): funcional, mas experimental para grafos altamente simétricos, em que o desempate do CANGEN é necessário para garantir unicidade.
- **`smiles_bond_count()`** retorna o número de arestas dirigidas do CSR (cada ligação é armazenada duas vezes); o número de ligações químicas é `num_edges / 2`.
- **Busca de subestrutura** ainda não usa as otimizações do VF2.

### 5. Features Fora de Escopo (Deliberado)

| Feature | Status | Razão |
|---------|--------|-------|
| **Fingerprints** (ECFP, MACCS) | Não planejado | Fora do escopo |
| **Coordenadas 3D** | Não planejado | Fora do escopo |
| **SMARTS/SMIRKS** | Não planejado | Fora do escopo |
| **Reações químicas** | Não planejado | Fora do escopo |

---

## Roadmap

Prioridades para as próximas versões (detalhes em [ROADMAP.md](https://github.com/CaioDamascenoAlves/libsml/blob/master/ROADMAP.md)):

1. **Agora**: medir novamente os níveis de anéis e validação completa (`0x03`, `0x07`).
2. **Próximo**: modelo de aromaticidade que não confie cegamente na entrada; correções do parser (ligação após fechamento de anel, códigos de erro); validação em escala de bilhões de moléculas (ZINC20, Enamine REAL).
3. **Futuro**: empacotamento do binding Python e binding Rust; inferência GNN e backend Vulkan estão pausados.

---

> **Filosofia**: Honestidade sobre limitações fortalece credibilidade acadêmica e adoção pragmática. Preferimos medir e documentar a realidade do que inventar narrativas.
