# Recursos de Acessibilidade

A libsml oferece mensagens de erro localizadas e descrições de estruturas em
linguagem natural, pensadas para software voltado a tecnologias assistivas, como
leitores de tela, e para estudantes que não falam inglês.

Os dois recursos ficam no cabeçalho opcional `smiles_i18n.h`:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
```

## Mensagens de Erro Multilíngues

`smiles_strerror(error, lang)` retorna a mensagem de um código `SmilesError` em:

- **Inglês** (`"en"`; também usado para `NULL` ou qualquer código de idioma não reconhecido)
- **Português** (`"pt-BR"` ou `"pt"`)
- **Espanhol** (`"es"` ou `"es-ES"`)

A string retornada é estática; não a libere. Passe apenas códigos definidos em
`SmilesError`: para outros valores no intervalo 0-499 a função não retorna uma
mensagem válida.

### Uso

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>

int main(void) {
    SmilesError error = SMILES_ERR_UNBALANCED_PARENTHESES;

    printf("EN: %s\n", smiles_strerror(error, "en"));
    printf("PT: %s\n", smiles_strerror(error, "pt-BR"));
    printf("ES: %s\n", smiles_strerror(error, "es"));

    /* Saída:
     * EN: Unbalanced parentheses in branch
     * PT: Parênteses desbalanceados na ramificação
     * ES: Paréntesis desbalanceados en la ramificación
     */
    return 0;
}
```

::: warning Códigos de erro de parsing malsucedido
`smiles_parse()` retorna `NULL` em caso de falha e atualmente não informa qual
erro ocorreu: `smiles_get_last_error(NULL)` sempre retorna
`SMILES_ERR_OUT_OF_MEMORY`. Use `smiles_strerror()` com um código de erro
determinado pelo seu próprio código.
:::

## Descrições Semânticas de Estruturas

`smiles_describe_structure(graph, lang)` produz uma descrição curta que um leitor
de tela pode ler no lugar da string SMILES bruta. Ela informa o número de átomos,
as contagens de átomos de C, O, N, S e P e, conforme o caso, o número de anéis
(número ciclomático `E − V + 1`) ou o número de pontos de ramificação (átomos com
mais de dois vizinhos).

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"
#include <stdio.h>

int main(void) {
    SmilesGraph* benzeno = smiles_parse("c1ccccc1");
    if (!benzeno) return 1;

    const char* idiomas[] = {"en", "pt-BR", "es"};
    for (int i = 0; i < 3; i++) {
        char* desc = smiles_describe_structure(benzeno, idiomas[i]);
        if (desc) {
            printf("%s: %s\n", idiomas[i], desc);
            smiles_free_string(desc); /* a descrição é alocada no heap */
        }
    }

    /* Saída:
     * en: Molecule with 6 atoms: 6 carbons. Contains 1 ring
     * pt-BR: Molécula com 6 átomos: 6 carbonos. Contém 1 anel
     * es: Molécula con 6 átomos: 6 carbonos. Contiene 1 anillo
     */

    smiles_graph_free(benzeno);
    return 0;
}
```

Limitações atuais da descrição:

- halogênios e outros elementos entram na contagem total de átomos, mas não são
  listados por elemento;
- a contagem de anéis supõe uma única molécula conexa (fragmentos separados por
  `.` não são considerados);
- o plural de "anel" está atualmente grafado de forma incorreta ("aneléis" em vez
  de "anéis") para moléculas com mais de um anel.

## Uso no Ensino

Esses recursos podem ajudar em:

- ensino de química em países de língua portuguesa e espanhola;
- material didático acessível para estudantes com deficiência visual;
- software que precisa expor a estrutura molecular a leitores de tela.

## Idiomas Suportados

| Idioma | Código | Mensagens de erro | Descrições |
|--------|--------|-------------------|------------|
| Inglês | `en` | Todos os códigos | Sim |
| Português | `pt-BR` | Todos os códigos | Sim |
| Espanhol | `es` | Todos os códigos | Sim |

## Códigos de Erro

`SmilesError` (declarado em `smiles.h`) tem `SMILES_SUCCESS` (0) e mais 16 códigos
de erro, agrupados por faixa:

| Faixa | Categoria | Códigos |
|-------|-----------|---------|
| 100-199 | Léxico | caractere inválido, fim inesperado da entrada, átomo entre colchetes malformado, número de anel inválido |
| 200-299 | Sintático | parênteses desbalanceados, anel não fechado, número de anel duplicado, ligação inválida, entrada vazia, ligação duplicada, ligação de um átomo consigo mesmo |
| 300-399 | Semântico | valência excedida, estereoquímica inválida, aromaticidade inválida |
| 400-499 | Recursos | falta de memória, estouro de pilha do parser |

## Desempenho

- **Busca de mensagem de erro**: O(1), tabelas estáticas de strings, sem alocação.
- **Geração de descrição**: O(V), uma alocação de 512 bytes no heap por chamada.

## Exemplos

Veja `examples/example_i18n_a11y.c` no repositório para uma demonstração completa.

## Contribuindo com Traduções

Contribuições para outros idiomas são bem-vindas. Veja o
[CONTRIBUTING.md](https://github.com/CaioDamascenoAlves/libsml/blob/master/CONTRIBUTING.md)
para as diretrizes.
