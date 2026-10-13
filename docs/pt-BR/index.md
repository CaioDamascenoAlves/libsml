# libsml

Biblioteca de análise SMILES de alto desempenho em C

## Características Principais

- **Rápido**: parse → grafo CSR a até 5,0M mol/s (12 threads; 0,83M mol/s em uma thread); 19–59× mais rápido que RDKit e ~22× mais rápido que OpenBabel †
- **Compacto**: ~1,9 KB por molécula mantida em memória, contra ~23 KB no RDKit e ~14 KB no OpenBabel
- **Percepção de anéis correta**: base mínima de ciclos (SSSR) verdadeira, Relevant Cycles e Unique Ring Families; 0 divergências em relação ao RingDecomposerLib em 2.854.815 moléculas do ChEMBL 36
- **Leve**: Header-only, zero dependências
- **Portável**: C99 puro
- **Multilíngue**: Mensagens de erro em 3 idiomas (en, pt-BR, es)
- **Acessível**: Descrições semânticas para leitores de tela

## Instalação Rápida

```c
#define SMILES_IMPLEMENTATION
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"   /* módulo opcional; inclui smiles.h */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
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

Benchmark no dataset Tox21 (7.831 moléculas), AMD Ryzen 5 5500U; números reproduzíveis em [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md):

| Comparação (single-thread) | libsml | RDKit 2025.09.3 | Speedup |
|----------------------------|--------|-----------------|---------|
| Parsing sintático | 1.350.000 mol/s | 69.694 (`sanitize=False`) | **~19×** |
| Pipeline completo (valência+anéis+aromaticidade) † | 700.000 mol/s | 11.775 (`sanitize=True`) | **~59×** |

Contra o OpenBabel 3.1.0 (`readstring`, 31.473 mol/s), o pipeline completo é ~22× mais rápido †.

† Provisório: medido com a percepção de anéis anterior, que não calculava uma SSSR verdadeira. Será medido novamente após a correção.

## Acessibilidade

libsml oferece suporte nativo (módulo opcional `smiles_i18n.h`) a:

- Mensagens de erro multilíngues (pt-BR, en, es)
- Descrições semânticas para leitores de tela
- Interface acessível para estudantes com deficiência visual

Veja [Guia de Acessibilidade](guide/acessibilidade.md) para mais detalhes.

## Documentação

- [Começando](getting-started.md)
- [Arquitetura](/architecture/design)
- [Acessibilidade](guide/acessibilidade.md)

## Licença

MIT License - veja [LICENSE](https://github.com/CaioDamascenoAlves/libsml/blob/master/LICENSE) para detalhes.
