# libsml

Biblioteca de análise SMILES de alto desempenho em C

## Características Principais

- **Rápido**: parse → grafo CSR a até 5,0M mol/s (12 threads); 19–59× mais rápido que RDKit
- **Leve**: Header-only, zero dependências
- **Portável**: C99 puro
- **Multilíngue**: Mensagens de erro em 3 idiomas (en, pt-BR, es)
- **Acessível**: Descrições semânticas para leitores de tela

## Instalação Rápida

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main() {
    // Analisar uma molécula SMILES
    SmilesGraph* etanol = smiles_parse("CCO");
    
    if (etanol == NULL) {
        // Obter erro em português
        SmilesError error = smiles_get_last_error(NULL);
        const char* msg = smiles_strerror(error, "pt-BR");
        printf("Erro: %s\n", msg);
        return 1;
    }
    
    // Gerar descrição acessível
    char* desc = smiles_describe_structure(etanol, "pt-BR");
    printf("Descrição: %s\n", desc);
    // Saída: "Molécula com 3 átomos: 2 carbonos, 1 oxigênio. Cadeia linear"
    
    free(desc);
    smiles_graph_free(etanol);
    return 0;
}
```

## Performance

Benchmark no dataset Tox21 (7.831 moléculas):

| Comparação (single-thread) | libsml | RDKit 2025.09.3 | Speedup |
|----------------------------|--------|-----------------|---------|
| Parsing sintático | 1.350.000 mol/s | 69.694 (`sanitize=False`) | **~19×** |
| Pipeline completo (valência+anéis+aromaticidade) † | 700.000 mol/s | 11.775 (`sanitize=True`) | **~59×** |

† Provisório: medido com a percepção de anéis anterior, que não calculava uma SSSR verdadeira. Será medido novamente após a correção.

## Acessibilidade

libsml é a **primeira biblioteca de quimioinformática** com suporte nativo a:

- Mensagens de erro multilíngues (pt-BR, en, es)
- Descrições semânticas para leitores de tela
- Interface acessível para estudantes com deficiência visual

Veja [Guia de Acessibilidade](guide/acessibilidade.md) para mais detalhes.

## Documentação

- [Começando](getting-started.md)
- [Arquitetura](architecture/design.md)
- [Acessibilidade](guide/acessibilidade.md)

## Licença

MIT License - veja [LICENSE](../LICENSE) para detalhes.
