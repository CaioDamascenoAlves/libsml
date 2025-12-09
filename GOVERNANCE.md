# Governança de IA - Projeto libsml

Este documento estabelece as diretrizes para interação com agentes de IA (CLI ou IDE) durante o desenvolvimento do projeto libsml.

## Contexto

O projeto libsml opera em **três dimensões simultâneas**:

1. **Código C de Baixo Nível**: Performance, segurança de memória, zero-copy
2. **Documentação Técnica (VitePress)**: Arquitetura, filosofia, design patterns
3. **Produção Acadêmica (LaTeX)**: Artigos científicos e tese

Cada dimensão exige um tom e rigor distintos, mas todas devem ser mantidas sincronizadas.

---

## System Prompt Global

**Copie este bloco como "Custom Instructions" ou "System Prompt" em seu agente CLI:**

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

---

## Stack de Documentação

### Decisão Arquitetural: Doxygen + VitePress

**Doxygen** (API Reference):
- Lê comentários dos arquivos `.h` e `.c`
- Gera XML/HTML da API automaticamente
- Padrão ouro para projetos C

**VitePress** (Narrativa):
- Documentação manual em Markdown
- Tutorial, filosofia, arquitetura, benchmarks
- Site estático moderno e rápido

**Integração**:
- VitePress linka para documentação Doxygen
- Mantenha separação clara: API (Doxygen) vs Conceitos (VitePress)

---

## Princípios de Design

### 1. Zero-Copy Parsing
- Minimize alocações dinâmicas
- Use ponteiros para strings de entrada (não copie)
- Considere arena allocation para nós do grafo

### 2. Memory Safety
- Valide limites de buffer
- Use `assert()` para invariantes
- Documente ownership de ponteiros

### 3. Data-Oriented Design
- Estruturas CSR (Compressed Sparse Row) para cache locality
- Separe dados quentes (hot) de frios (cold)
- Considere SoA (Struct of Arrays) vs AoS (Array of Structs)

### 4. Complexidade Algorítmica
- Sempre documente Big O de funções críticas
- Target: O(n) para parsing linear, O(1) para consultas de adjacência

---

## Fluxo de Trabalho

### Terminal 1: Desenvolvimento
```bash
# Código C puro
vim src/parser.c
```

### Terminal 2: Agente CLI
```bash
# Atualização automática de docs
aider --message "Atualize system-design.md com a nova struct SmilesGraph"

# Geração de LaTeX
aider --message "Escreva a seção de Metodologia sobre o algoritmo de tokenização"
```

### Regra de Sincronia
**Sempre que terminar uma funcionalidade**:
1. Commit do código
2. Peça ao agente para atualizar documentação relevante
3. Se for decisão de design importante, adicione ao LaTeX

---

## Estrutura de Commits

```
feat(parser): implement ring closure detection
docs(arch): add FSM diagram for tokenizer
paper(methodology): explain CSR graph structure
test(parser): add ring notation test cases
```

Prefixos obrigatórios:
- `feat`, `fix`, `refactor`: Código
- `docs`: VitePress/Markdown
- `paper`: LaTeX (artigos/tese)
- `test`: Testes unitários

---

## Padrões de Código C

### Comentários Doxygen
```c
/**
 * @brief Parse a SMILES string into a molecular graph
 * @param smiles_string Input SMILES notation (null-terminated)
 * @return Pointer to SmilesGraph or NULL on error
 * @note Caller must free graph with smiles_graph_free()
 * @complexity O(n) where n is length of input string
 */
SmilesGraph* smiles_parse(const char* smiles_string);
```

### Nomenclatura
- **Funções públicas**: `smiles_*` (namespace explícito)
- **Funções privadas**: `static` + `_internal` suffix
- **Constantes**: `SMILES_MAX_ATOMS`
- **Tipos**: `CamelCase` para structs públicas

---

## Checklist de Qualidade

Antes de cada commit:

- [ ] Código compila sem warnings (`-Wall -Wextra -pedantic`)
- [ ] Testes passam
- [ ] Comentários Doxygen em funções públicas
- [ ] TODO.md atualizado se necessário
- [ ] Documentação técnica sincronizada (se mudança arquitetural)

---

## Referências

- **Código**: K&R "The C Programming Language"
- **Algoritmos**: Cormen et al. "Introduction to Algorithms"
- **LaTeX**: ABNT NBR 10520 (Citações) e NBR 6023 (Referências)
- **SMILES**: OpenSMILES Specification v1.0

---

**Última revisão**: 8 de dezembro de 2025
