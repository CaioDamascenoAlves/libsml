# Design Philosophy

## Princípios

1. **Simplicidade**: Uma função, um propósito
2. **Zero Copy**: Minimize alocações
3. **Fail Fast**: Erros explícitos, não silenciosos

## Arquitetura

```
Input SMILES
    ↓
Tokenizer (DFA, zero-copy)
    ↓
Parser (iterativo, pilha explícita de ramificações)
    ↓
Graph Builder (CSR, counting sort dos graus em O(V + E))
    ↓
Validação de valência (padrão de smiles_parse)
    ↓
Percepção de anéis e aromaticidade (opcionais, smiles_parse_ex)
    ↓
SmilesGraph
```

A percepção de anéis calcula uma base mínima de ciclos verdadeira (SSSR), os Relevant Cycles e as Unique Ring Families (famílias de ciclos relevantes de Vismara; URFs conforme Kolodzik et al., 2012, e RingDecomposerLib). O resultado é canônico e independente da ordem dos átomos, sem limite de tamanho de anel, e a decomposição é iterativa. Em 2.854.815 moléculas do ChEMBL 36 não houve nenhuma divergência em relação ao RingDecomposerLib. A aromaticidade aplica a regra de Hückel aos ciclos relevantes de tamanho 3 a 8, exigindo átomos com hibridização sp2 (concordância de 99,84% dos átomos aromáticos com o RDKit no ChEMBL 36).

## CSR (Compressed Sparse Row)

Por que CSR?

- **Cache-friendly**: dados contíguos na memória
- **Espaço eficiente**: O(V + E) vs O(V²) para matrizes
- **Graph algorithms**: perfeito para BFS/DFS

## Decisões de Design

- **Header-only**: inspirado em stb, facilita integração; núcleo `smiles.h` mais três módulos opcionais (`smiles_algorithms.h`, `smiles_properties.h`, `smiles_i18n.h`)
- **C99**: portabilidade máxima
- **Sem malloc desnecessário**: os arrays do grafo ocupam um único bloco contíguo; `smiles_parse_into` permite alocá-lo em uma `SmilesArena` para processamento em lote
