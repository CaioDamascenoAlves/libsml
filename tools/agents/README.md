# Agentes IA para libsml

Esta pasta contém prompts padronizados e configurações para agentes CLI (aider, cursor, etc.).

## Estrutura

```
tools/agents/
├── README.md           # Este arquivo
└── prompts/            # Prompts padronizados
    ├── README.md       # Índice e guia de uso
    ├── 01-latex-architect.md
    ├── 02-software-architect.md
    ├── 03-bibliographic-researcher.md
    ├── 04-code-documenter.md
    └── 05-test-generator.md
```

## Quick Start

### 1. Configure o System Prompt
Veja [../../GOVERNANCE.md](../../GOVERNANCE.md) para o system prompt global.

### 2. Use os Prompts Padronizados
Acesse `prompts/README.md` para índice completo e exemplos.

### 3. Configure o aider (Opcional)
O arquivo `.aider.conf.yml` na raiz já está pré-configurado.

```bash
# Use aider com config automática
cd libsml
aider
```

## Filosofia

**Três Dimensões Simultâneas**:
1. Código C de baixo nível
2. Documentação técnica (VitePress)
3. Produção acadêmica (LaTeX)

**Regras de Ouro**:
- NO EMOJIS
- C99/ANSI C apenas
- LaTeX padrão
- Tom formal e técnico

## Exemplos Rápidos

### Documentar função
```bash
aider --message "Documente a função smiles_parse com Doxygen seguindo prompt 04"
```

### Gerar testes
```bash
aider --message "Gere suíte de testes para tokenizer seguindo prompt 05"
```

### Escrever LaTeX
```bash
aider --message "Escreva seção Related Work seguindo prompt 03"
```

## Leia Mais

- [prompts/README.md](./prompts/README.md) - Guia completo de prompts
- [../../GOVERNANCE.md](../../GOVERNANCE.md) - Governança do projeto
- [../../CONTRIBUTING.md](../../CONTRIBUTING.md) - Como contribuir
