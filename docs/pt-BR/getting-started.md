# Começando

## Instalação

libsml é uma biblioteca header-only (estilo stb). Copie `include/smiles.h` para
o seu projeto e, em **exatamente um** arquivo-fonte, defina a macro de
implementação antes de incluí-lo:

```c
#define SMILES_IMPLEMENTATION
#include "smiles.h"
```

Sozinho, `smiles.h` converte SMILES em grafos CSR e realiza validação de
valência, percepção de anéis e detecção de aromaticidade. Três módulos opcionais
acrescentam funcionalidades; cada um inclui `smiles.h` por conta própria e tem a
sua própria macro de implementação:

| Cabeçalho | Macro de implementação | Fornece |
|-----------|------------------------|---------|
| `smiles_properties.h` | `SMILES_PROPERTIES_IMPLEMENTATION` | LogP, TPSA, massa molecular, contagem de ligações de hidrogênio, Lipinski |
| `smiles_algorithms.h` | `SMILES_ALGORITHMS_IMPLEMENTATION` | Algoritmos de grafos (centralidade, comunidades, caminhos mínimos, busca de subestruturas) |
| `smiles_i18n.h` | `SMILES_I18N_IMPLEMENTATION` | Mensagens de erro em inglês, português e espanhol; descrições estruturais |

### Requisitos

- Compilador compatível com C99 (GCC, Clang, MSVC)
- Biblioteca padrão C
- Sem dependências externas

## Início Rápido

### Parsing Básico

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"

int main(void) {
    /* Analisar uma molécula simples (etanol) */
    SmilesGraph* grafo = smiles_parse("CCO");

    if (grafo == NULL) {
        fprintf(stderr, "Falha ao analisar SMILES\n");
        return 1;
    }

    printf("Molécula analisada com %d átomos\n", smiles_atom_count(grafo));
    /* O CSR armazena cada ligação nos dois sentidos */
    printf("Número de ligações: %d\n", smiles_bond_count(grafo) / 2);

    smiles_graph_free(grafo);
    return 0;
}
```

### Compilar e Executar

```bash
gcc -std=c99 -O2 -Iinclude -o exemplo exemplo.c -lm
./exemplo
```

Saída:
```
Molécula analisada com 3 átomos
Número de ligações: 2
```

## Tratamento de Erros

`smiles_parse()` retorna `NULL` para qualquer entrada inválida (erro de sintaxe,
violação de valência, autoligação como `C11`, ligação duplicada como `C1C1`,
fechamento de anel sem par como `C1CC`) e em caso de falha de alocação:

```c
SmilesGraph* grafo = smiles_parse("C(C)(C)(C)(C)C"); /* Inválido: carbono pentavalente */

if (grafo == NULL) {
    printf("SMILES inválido\n");
}
```

::: warning Limitação atual
A causa específica de uma falha de parsing ainda não é informada:
`smiles_get_last_error(NULL)` sempre retorna `SMILES_ERR_OUT_OF_MEMORY`. Trate um
resultado `NULL` como "entrada inválida ou não analisável".
:::

O módulo `smiles_i18n.h` traduz qualquer código `SmilesError` para inglês,
português ou espanhol:

```c
#include <stdio.h>
#define SMILES_IMPLEMENTATION
#include "smiles.h"
#define SMILES_I18N_IMPLEMENTATION
#include "smiles_i18n.h"

int main(void) {
    SmilesError erro = SMILES_ERR_UNCLOSED_RING;

    printf("EN: %s\n", smiles_strerror(erro, "en"));
    printf("PT: %s\n", smiles_strerror(erro, "pt-BR"));
    printf("ES: %s\n", smiles_strerror(erro, "es"));
    return 0;
}
```

Saída:
```
EN: Ring closure marker without matching pair
PT: Marcador de fechamento de anel sem par correspondente
ES: Marcador de cierre de anillo sin par correspondiente
```

## Casos de Uso Comuns

### 1. Validação de Moléculas

```c
bool valido = smiles_validate("c1ccccc1");   /* true */
bool invalido = smiles_validate("C1CC");     /* false: anel não fechado */
```

### 2. Contagem de Átomos

```c
void contar_atomos(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    int i;
    if (!grafo) return;

    for (i = 0; i < grafo->num_atoms; i++) {
        printf("Átomo %d: tipo=%d\n", i, (int)grafo->atoms[i].type);
    }

    smiles_graph_free(grafo);
}
```

### 3. Análise de Grafos

```c
void analisar_grafo(const char* smiles) {
    SmilesGraph* grafo = smiles_parse(smiles);
    int i;
    if (!grafo) return;

    printf("Átomos: %d\n", grafo->num_atoms);
    printf("Ligações: %d\n", grafo->num_edges / 2);

    /* Acessar a representação CSR */
    for (i = 0; i < grafo->num_atoms; i++) {
        int grau = grafo->row_ptr[i + 1] - grafo->row_ptr[i];
        printf("Átomo %d tem grau %d\n", i, grau);
    }

    smiles_graph_free(grafo);
}
```

### 4. Anéis e Aromaticidade

`smiles_parse()` não realiza a percepção de anéis. Solicite-a com `smiles_parse_ex()`:

```c
SmilesGraph* g = smiles_parse_ex("c1ccc2ccccc2c1", SMILES_PARSE_FULL_VALIDATION);
if (g) {
    printf("Anéis do SSSR: %d\n", g->ring_count);                /* 2 */
    printf("Famílias de anéis: %d\n", smiles_urf_count(g));     /* 2 */
    printf("Menor anel no átomo 0: %d\n",
           smiles_atom_smallest_ring(g, 0));                     /* 6 */
    smiles_graph_free(g);
}
```

A percepção de anéis calcula uma base mínima de ciclos (SSSR), os ciclos
relevantes e as Famílias Únicas de Anéis (URFs); consulte
[Ring Perception](/api/reference#ring-perception).

## Dicas de Performance

### 1. Escolha o Nível de Validação

Cada nível acrescenta trabalho. Vazão em uma thread no ChEMBL (2,85M moléculas,
AMD Ryzen 5 5500U, [`CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md)):

| Chamada | Nível | 1 thread |
|---------|-------|----------|
| `smiles_parse_ex(s, SMILES_PARSE_SYNTAX_ONLY)` | `0x00` | 0,83M mol/s |
| `smiles_parse(s)` | `0x01` (valência) | 0,63M mol/s |
| `smiles_parse_ex(s, SMILES_PARSE_FULL_VALIDATION)` † | `0x07` | 0,42M mol/s |

† Provisório: medido com a percepção de anéis anterior, que não calculava um SSSR verdadeiro. Nova medição pendente após a correção da percepção de anéis.

### 2. Parsing em Lote com Arena

`smiles_parse_into()` coloca cada grafo em uma arena do chamador, de modo que um
lote precisa de uma única alocação em vez de uma por molécula:

```c
const char* moleculas[] = {"CCO", "c1ccccc1", "CC(C)C"};
SmilesArena arena;
int i;

smiles_arena_init(&arena, 1 << 20); /* 1 MiB */
for (i = 0; i < 3; i++) {
    SmilesGraph* g = smiles_parse_into(moleculas[i], &arena,
                                       SMILES_PARSE_VALIDATE_VALENCE);
    if (g) {
        /* Processar... */
    }
    smiles_arena_reset(&arena);
}
smiles_arena_destroy(&arena);
```

Se você ativar `SMILES_PARSE_DETECT_RINGS`, chame `smiles_graph_free(g)` antes de
`smiles_arena_reset()`: os dados de anéis são sempre alocados no heap.

### 3. Gerenciamento de Memória

Sempre libere os grafos retornados por `smiles_parse()` e `smiles_parse_ex()`:

```c
SmilesGraph* grafo = smiles_parse("CCO");
/* ... usar grafo ... */
smiles_graph_free(grafo);
```

### 4. Flags de Compilação

Para máxima performance:

```bash
gcc -std=c99 -O3 -march=native -flto -Iinclude -o rapido exemplo.c -lm
```

## Próximos Passos

- Leia a [Referência da API](/api/reference)
- Leia o guia de [Arquitetura](/architecture/design)
- Explore os [Recursos de Acessibilidade](/pt-BR/guide/acessibilidade)
- Veja os [Exemplos](/examples/)
- Consulte os [Benchmarks](/benchmarks/performance)

## Suporte

- GitHub Issues: [Reportar um bug](https://github.com/CaioDamascenoAlves/libsml/issues)
- Documentação: [Site da libsml](https://caiodamascenoalves.github.io/libsml/)
- Licença: MIT
