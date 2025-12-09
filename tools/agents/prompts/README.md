# Guia de Prompts para Agentes IA

Este diretório contém prompts padronizados para uso com agentes CLI (aider, cursor, etc.) no projeto libsml.

## Índice de Prompts

| # | Nome | Propósito | Quando Usar |
|---|------|-----------|-------------|
| 01 | [Arquiteto LaTeX](./01-latex-architect.md) | Estruturar papers acadêmicos | Início do projeto, reorganização |
| 02 | [Arquiteto Software](./02-software-architect.md) | Documentação técnica VitePress | Design de features, arquitetura |
| 03 | [Pesquisador Bibliográfico](./03-bibliographic-researcher.md) | Transformar pesquisa em LaTeX | Revisão de literatura, resultados |
| 04 | [Documentador Código](./04-code-documenter.md) | Sincronizar código e docs | Após implementar funções |
| 05 | [Gerador Testes](./05-test-generator.md) | Criar suítes de teste | TDD, cobertura, regressão |

## Quick Start

### 1. Configure o System Prompt Global

Copie de `GOVERNANCE.md`:

```
ROLE: Senior Computer Science Researcher & Systems Architect.
LANGUAGE: Portuguese (Brazil) for explanations, English for Code/Comments/Commit Messages.
TONE: Formal, Academic, Pragmatic, Extremely Technical. No conversational filler.

STRICT GUIDELINES:
1. NO EMOJIS. Never use emojis in output.
2. LATEX: Use standard LaTeX syntax. For equations, use $$...$$.
3. CODE: Standard C99/ANSI C. No C++ features unless explicitly requested.
4. CITATIONS: Follow ABNT (Brazilian) or IEEE standards strictly.
5. FORMAT: Use Markdown for structure. Use bolding for emphasis on technical terms only.
6. PHILOSOPHY: Focus on "Zero-copy", "Memory Safety", "Data-Oriented Design".
```

### 2. Escolha o Prompt Apropriado

```bash
# Exemplo: Documentar nova função
cat tools/agents/prompts/04-code-documenter.md

# Copie o prompt e substitua [COLE O CÓDIGO AQUI]
# Cole no seu agente CLI
```

### 3. Workflow Típico

```bash
# Terminal 1: Desenvolvimento
vim src/parser.c
# ... implementa função ...

# Terminal 2: Agente
aider --message "$(cat tools/agents/prompts/04-code-documenter.md)"
# Cola o código quando solicitado

# Terminal 3: Validação
make test
make docs
```

## Ferramentas Recomendadas

### Agentes CLI

- **aider**: Edição de código com contexto
- **cursor**: IDE com IA integrada
- **GitHub Copilot**: Autocompletion inteligente

### Validação

- **Doxygen**: Geração de API docs
- **VitePress**: Site de documentação
- **Markdownlint**: Validação de Markdown
- **pdflatex**: Compilação LaTeX

## Exemplos de Uso

### Exemplo 1: Documentar Struct

```bash
# 1. Implemente a struct
cat >> include/smiles.h << 'EOF'
typedef struct {
    int* ring_ids;
    int* atom_indices;
    int capacity;
    int count;
} RingTable;
EOF

# 2. Invoque agente
aider --message "Documente a struct RingTable com Doxygen e atualize docs/architecture/data-structures.md"
```

### Exemplo 2: Gerar Seção LaTeX

```bash
# 1. Execute benchmark
python tools/benchmarks/benchmark.py > results.txt

# 2. Transforme em LaTeX
aider --file papers/sbc_article/results.tex \
      --message "$(cat tools/agents/prompts/03-bibliographic-researcher.md) 
      Use os dados de results.txt para gerar tabela e análise"
```

### Exemplo 3: TDD

```bash
# 1. Gere testes ANTES de implementar
aider --message "$(cat tools/agents/prompts/05-test-generator.md)
Função: bool smiles_parse_aromatic(char c)"

# 2. Implemente até testes passarem
vim src/tokenizer.c
make test
```

## Customização de Prompts

### Adicionar Novo Prompt

1. Crie arquivo `XX-nome-descritivo.md`
2. Use template:

```markdown
# Prompt X: Nome

## Contexto
[Quando usar]

## Prompt Completo
```
[Prompt literal para copiar]
```

## Quando Usar
[Situações específicas]

## Output Esperado
[Exemplos de output]

## Validação
[Como verificar qualidade]
```

3. Adicione ao índice deste README

### Variações de Prompt

Para projetos relacionados mas diferentes:
- Modifique seção "DIRETRIZES"
- Mantenha estrutura padrão
- Documente diferenças

## Troubleshooting

### Agente Ignora Diretrizes

**Solução**: Reforce o System Prompt no início da conversa

```
LEMBRETE: NO EMOJIS. LATEX standard syntax. C99 only.
```

### Output Muito Verboso

**Solução**: Adicione ao prompt:

```
FORMATO DE SAÍDA:
- Seja extremamente conciso
- Apenas código/LaTeX, sem explicações
- Uma linha de confirmação no final
```

### Citações LaTeX Incorretas

**Solução**: Forneça arquivo `.bib` no contexto

```bash
aider --read papers/bib/references.bib \
      --message "Escreva Related Work usando APENAS refs deste .bib"
```

## Contribuindo

Para adicionar novos prompts:

1. Teste exaustivamente (mínimo 5 iterações)
2. Documente edge cases
3. Adicione exemplos de output
4. Submeta PR com justificativa

---

**Manutenção**: Revisar prompts a cada milestone do projeto
**Versionamento**: Prompts seguem versionamento semântico do libsml
