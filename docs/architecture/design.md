# Design Philosophy

## Princípios

1. **Simplicidade**: Uma função, um propósito
2. **Zero Copy**: Minimize alocações
3. **Fail Fast**: Erros explícitos, não silenciosos

## Arquitetura

```
Input SMILES
    ↓
Tokenizer (Lexer)
    ↓
Parser (FSM)
    ↓
Graph Builder (CSR)
    ↓
SmilesGraph
```

## CSR (Compressed Sparse Row)

Por que CSR?

- **Cache-friendly**: dados contíguos na memória
- **Espaço eficiente**: O(V + E) vs O(V²) para matrizes
- **Graph algorithms**: perfeito para BFS/DFS

## Decisões de Design

- **Header-only**: inspirado em stb, facilita integração
- **C99**: portabilidade máxima
- **Sem malloc desnecessário**: pools de memória no futuro
