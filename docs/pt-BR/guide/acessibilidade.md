# Recursos de Acessibilidade

libsml foi projetado para ser acessível a todos os usuários, incluindo aqueles que utilizam tecnologias assistivas como leitores de tela.

## Mensagens de Erro Multilíngues

As mensagens de erro estão disponíveis em três idiomas:

- **Inglês** (padrão)
- **Português** (pt-BR)
- **Espanhol** (es)

### Uso

```c
#include "smiles.h"

SmilesGraph* graph = smiles_parse("invalid");
if (graph == NULL) {
    SmilesError error = smiles_get_last_error(NULL);
    
    // Obter erro em inglês
    const char* msg_en = smiles_strerror(error, "en");
    printf("EN: %s\n", msg_en);
    
    // Obter erro em português
    const char* msg_pt = smiles_strerror(error, "pt-BR");
    printf("PT: %s\n", msg_pt);
    
    // Obter erro em espanhol
    const char* msg_es = smiles_strerror(error, "es");
    printf("ES: %s\n", msg_es);
}
```

## Descrições Semânticas de Estruturas

libsml pode gerar descrições legíveis de estruturas moleculares, tornando-o acessível para pesquisadores com deficiência visual:

```c
SmilesGraph* benzeno = smiles_parse("c1ccccc1");

// Descrição em inglês
char* desc_en = smiles_describe_structure(benzeno, "en");
printf("%s\n", desc_en);
// Saída: "Molecule with 6 atoms: 6 carbons. Contains 1 ring"

// Descrição em português
char* desc_pt = smiles_describe_structure(benzeno, "pt-BR");
printf("%s\n", desc_pt);
// Saída: "Molécula com 6 átomos: 6 carbonos. Contém 1 anel"

free(desc_en);
free(desc_pt);
smiles_graph_free(benzeno);
```

## Benefícios para a Educação

Esses recursos tornam libsml ideal para:

- **Ensino de química** em países não anglófonos
- **Aprendizado inclusivo** para estudantes com deficiência visual
- **Compatibilidade com leitores de tela** para software acessível
- **Colaboração internacional** com suporte multilíngue consistente

## Idiomas Suportados

| Idioma | Código | Status |
|--------|--------|--------|
| Inglês | `en` | Completo |
| Português | `pt-BR` | Completo |
| Espanhol | `es` | Completo |

## Códigos de Erro

libsml usa um sistema de erros estruturado com 16 códigos de erro:

| Faixa | Categoria | Descrição |
|-------|-----------|-----------|
| 100-199 | Léxico | Caracteres inválidos, tokens |
| 200-299 | Sintático | Parênteses desbalanceados, anéis |
| 300-399 | Semântico | Hipervalência, ligações inválidas |
| 400-499 | Recursos | Falhas de alocação de memória |

## Performance

Os recursos de acessibilidade têm sobrecarga mínima de performance:

- **Busca de erro**: O(1) com arrays estáticos
- **Geração de descrição**: O(V + E) onde V = átomos, E = ligações
- **Zero alocações** para mensagens de erro (strings estáticas)

## Exemplos

Veja `examples/example_i18n_a11y.c` para uma demonstração completa dos recursos de acessibilidade.

## Contribuindo com Traduções

Aceitamos contribuições para idiomas adicionais! Veja [CONTRIBUTING.md](../../CONTRIBUTING.md) para diretrizes.
