# libsml Documentation

Bem-vindo à documentação da **libsml** - uma biblioteca minimalista para parsing SMILES em C puro.

## O Que É SMILES?

SMILES (Simplified Molecular Input Line Entry System) é uma notação química que representa estruturas moleculares como strings:

- `CCO` - Etanol
- `c1ccccc1` - Benzeno
- `CC(C)C` - Isobutano

## Por Que libsml?

- **Zero dependências**: apenas C99 padrão
- **Header-only**: inclua e pronto
- **Educacional**: código limpo e comentado
- **Performático**: estruturas otimizadas (CSR)

## Quick Start

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    SmilesGraph* g = smiles_parse("CCO");
    smiles_print_graph(g);
    smiles_graph_free(g);
    return 0;
}
```

## Conteúdo

- [Arquitetura](./architecture/)
- [API Reference](./api/)
- [Exemplos](./examples/)

---

**Status**: MVP em desenvolvimento
