# Guia de Contribuição - libsml

Obrigado pelo interesse em contribuir com o libsml! Este documento estabelece as diretrizes para contribuições de código, documentação e pesquisa.

## Princípios

1. **Qualidade sobre Quantidade**: Preferimos uma função bem testada e documentada a dez funções incompletas
2. **Rigor Acadêmico**: Toda decisão de design deve ser justificável em paper
3. **Performance First**: Se não for mais rápido que alternativas, não vale a pena

## Processo de Contribuição

### 1. Issues

Antes de começar:
- Verifique issues existentes
- Para features grandes, abra issue de discussão primeiro
- Use labels: `bug`, `enhancement`, `documentation`, `research`

### 2. Development Workflow

```bash
# Fork e clone
git clone https://github.com/seu-usuario/libsml.git
cd libsml

# Crie branch descritiva
git checkout -b feat/ring-closure-parser

# Configure ambiente
make test  # Deve passar antes de começar

# Desenvolva com TDD
# 1. Escreva teste
vim tests/test_parser.c

# 2. Implemente
vim src/parser.c

# 3. Verifique
make test
make memcheck

# Commit com mensagens convencionais
git commit -m "feat(parser): implement ring closure detection

- Add support for single digit rings (1-9)
- Add support for double digit rings (%10-%99)
- Update FSM diagram in docs

Refs #42"
```

### 3. Pull Request

**Checklist obrigatório**:
- [ ] Testes passam (`make test`)
- [ ] Sem memory leaks (`make memcheck`)
- [ ] Código compila sem warnings (`-Wall -Wextra -pedantic`)
- [ ] Comentários Doxygen em funções públicas
- [ ] Documentação atualizada (`docs/`)
- [ ] TODO.md atualizado se necessário
- [ ] CHANGELOG.md atualizado

**Template de PR**:
```markdown
## Descrição
[Explique o que foi implementado e por quê]

## Motivação e Contexto
[Referências a issues, papers, benchmarks]

## Tipo de Mudança
- [ ] Bug fix
- [ ] Nova feature
- [ ] Breaking change
- [ ] Documentação

## Testes
[Como você testou? Resultados de benchmarks?]

## Impacto em Performance
[Análise Big O, medições de tempo/memória]
```

## Padrões de Código

### Estilo C

```c
// Bom: Nomenclatura clara, comentários Doxygen
/**
 * @brief Parse atom symbol and update parser state
 * @complexity O(1)
 */
static bool parse_atom_symbol(ParserState* state, char symbol) {
    if (!isalpha(symbol)) {
        return false;
    }
    
    SmilesAtomType type = char_to_atom(symbol);
    return add_atom_to_graph(state->graph, type);
}

// Ruim: Nome genérico, sem docs, lógica confusa
bool process(void* s, char c) {
    if (c >= 'A' && c <= 'Z') {
        // ...
    }
}
```

### Convenções

- **Indentação**: 4 espaços (não tabs)
- **Chaves**: K&R style (abertura na mesma linha)
- **Nomes**: `snake_case` para funções, `CamelCase` para tipos
- **Constantes**: `SCREAMING_SNAKE_CASE`
- **Headers**: Include guards `#ifndef LIBSML_FILENAME_H`

### Comentários

```c
// Comentários de linha única para lógica interna
// Não estado o óbvio: "incrementa i" é inútil

/* Comentários multilinhas para blocos complexos
 * Explique o "por quê", não o "o quê"
 */

/**
 * Doxygen para API pública
 * Deve incluir @brief, @param, @return, @complexity
 */
```

## Documentação

### Quando Atualizar Docs

| Mudança | Docs a Atualizar |
|---------|------------------|
| Nova função pública | Doxygen + API reference |
| Mudança de algoritmo | Architecture docs + diagrama |
| Nova feature | Tutorial + examples |
| Performance improvement | Benchmark results |
| Bug fix | CHANGELOG + issue referência |

### Estrutura de Documentação

```
docs/
├── api/              # Referência de funções (gerado por Doxygen)
├── architecture/     # Design decisions, diagramas
├── tutorials/        # Guias passo-a-passo
└── benchmarks/       # Resultados de performance
```

## Testes

### Pirâmide de Testes

```
        /\
       /  \  Unit Tests (muitos)
      /____\
     /      \
    /        \ Integration Tests (poucos)
   /__________\
  /            \
 /  End-to-End  \ (muito poucos)
/________________\
```

### Cobertura Mínima

- **Funções públicas**: 100%
- **Código total**: > 80%
- **Edge cases**: todos os caminhos de erro

### Estrutura de Teste

```c
void test_feature_scenario() {
    // Arrange: Setup
    SmilesGraph* g = NULL;
    
    // Act: Execute
    g = smiles_parse("CCO");
    
    // Assert: Verify
    assert(g != NULL);
    assert(g->num_atoms == 3);
    
    // Cleanup
    smiles_graph_free(g);
}
```

## Contribuições Acadêmicas

### Papers

Se sua contribuição resultar em publicação:
1. Adicione referência em `papers/bib/references.bib`
2. Mencione no CHANGELOG
3. Link na documentação relevante

### Experimentos

Para adicionar benchmarks:
1. Crie script em `tools/benchmarks/`
2. Documente metodologia
3. Forneça dados brutos (CSV/JSON)
4. Inclua análise estatística

## Revisão de Código

### O Que Revisores Verificam

- **Correção**: Código faz o que promete?
- **Performance**: Há gargalos óbvios?
- **Segurança**: Vulnerabilidades de memória?
- **Manutenibilidade**: Próximo dev entenderá?
- **Testes**: Cobertura adequada?

### Etiqueta

- Seja construtivo, não destrutivo
- Sugira alternativas, não apenas critique
- Use "nit:" para comentários menores
- Aprove com "LGTM" (Looks Good To Me)

## Comunidade

### Canais

- **Issues**: Discussões técnicas
- **Discussions**: Perguntas e ideias
- **Pull Requests**: Code review

### Código de Conduta

Resumo:
- Respeito profissional
- Foco técnico
- Zero tolerância para discriminação

Detalhes: [CODE_OF_CONDUCT.md](./CODE_OF_CONDUCT.md)

## Reconhecimento

Contribuidores são creditados em:
- `CONTRIBUTORS.md`
- Comentários de autoria em arquivos significativos
- Papers acadêmicos (se aplicável)

---

**Dúvidas?** Abra uma issue com label `question`

**Obrigado por contribuir com a ciência e software livre!**
