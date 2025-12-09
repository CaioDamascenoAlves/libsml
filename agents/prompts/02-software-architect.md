# Prompt 2: Arquiteto de Software

## Contexto
Use este prompt para gerar documentação técnica detalhada em Markdown (para VitePress).

---

## Prompt Completo

```
Atue como Engenheiro de Software Sênior especializado em C e Sistemas Embarcados.
Preciso documentar a arquitetura da biblioteca `libsml`. A documentação será renderizada via VitePress, portanto, preciso de arquivos Markdown (.md) técnicos e densos.

Gere os seguintes arquivos de documentação conceitual:

1. `docs/architecture/philosophy.md`:
   - Explique por que escolhemos C99 e não C++ ou Rust.
   - Detalhe o conceito de "Arena Allocation" vs "Malloc per Node".
   - Explique o "Zero-Copy Parsing" usando ponteiros.

2. `docs/architecture/system-design.md`:
   - Descreva o pipeline: Input String -> Tokenizer (DFA) -> Parser (Shunting Yard) -> CSR Graph.
   - Utilize mermaid.js para desenhar o diagrama de fluxo de dados.
   - Explique a estrutura de dados "Bipartite Graph" para suportar hipergrafos futuros.

3. `docs/dev/tdd-strategy.md`:
   - Defina como será o TDD em C (usaremos Unity ou CUnit?).
   - Escreva 3 casos de teste teóricos para o Tokenizer (ex: átomo simples, anel, erro de sintaxe).

4. `TODO.md`:
   - Crie um roadmap pragmático dividido em: "Fase 1: Lexer/Tokenizer", "Fase 2: Parser Linear", "Fase 3: Ciclos e Anéis", "Fase 4: Otimização CSR".

DIRETRIZES:
Seja brutalmente técnico. Evite linguagem de marketing. Foco em performance, cache locality e complexidade algorítmica (Big O).
```

---

## Quando Usar

- **Design Inicial**: Antes de escrever código complexo
- **Documentação de Features**: Após implementar nova funcionalidade
- **Code Review**: Para explicar decisões arquiteturais

---

## Output Esperado

Arquivos Markdown com:
- Diagramas Mermaid
- Análise de complexidade
- Trade-offs técnicos justificados
- Referências a papers relevantes

---

## Exemplo de Invocação

```bash
# Após implementar struct SmilesGraph
aider --message "Documente a estrutura SmilesGraph em docs/architecture/data-structures.md. Explique a escolha de CSR e compare com lista de adjacência tradicional. Inclua análise Big O."
```

---

## Validação

```bash
# Verificar se Markdown é válido
markdownlint docs/**/*.md

# Preview VitePress local
cd docs
npm run dev
```
