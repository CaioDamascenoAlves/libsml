# Prompt 1: Arquiteto de LaTeX

## Contexto
Use este prompt para inicializar ou reestruturar os documentos acadêmicos (tese e artigo SBC).

---

## Prompt Completo

```
Atue como meu Orientador de Escrita Acadêmica. Preciso estruturar o repositório para comportar duas produções bibliográficas simultâneas sobre uma nova biblioteca de parsing de SMILES em C baseada em Autômatos e Hipergrafos.

1. OBJETIVO 1: Uma Tese/Monografia (formato longo, estrutura UFOP/ABNT).
2. OBJETIVO 2: Um Artigo para conferência (SBC - Sociedade Brasileira de Computação), limite de 12-14 páginas, duas colunas.

AÇÃO REQUERIDA:
Gere a estrutura de pastas e os arquivos principais .tex para ambos, compartilhando o mesmo arquivo de referências (bibtex).

REQUISITOS ESTRUTURAIS:
- Pasta `papers/sbc_article/`: Deve conter o `sbc-template.sty` e o `main.tex`.
- Pasta `papers/thesis/`: Deve conter capítulos separados (`intro.tex`, `literature.tex`, `methodology.tex`, `results.tex`).
- Pasta `papers/bib/`: Arquivo `references.bib` centralizado.

CONTEÚDO INICIAL:
- Crie o `references.bib` preenchido com 3 referências fictícias mas realistas (baseadas em: RDKit paper, Algoritmo de Shunting Yard, Teoria de Grafos Químicos) para testar a compilação.
- Escreva o `main.tex` do Artigo SBC com o Título Provisório: "Libsml: Uma Abordagem de Alta Performance para Parsing de SMILES Utilizando Autômatos Finitos e Estruturas de Dados Orientadas a Dados".
- Escreva o Resumo (Abstract) focado na lacuna de performance do RDKit e na solução proposta.

SAÍDA ESPERADA:
Script bash para criar as pastas e o conteúdo dos arquivos .tex e .bib.
```

---

## Quando Usar

- **Inicial**: Ao começar o projeto acadêmico
- **Expansão**: Ao adicionar novos capítulos à tese
- **Refactoring**: Ao reorganizar estrutura dos papers

---

## Output Esperado

O agente deve gerar:
1. Scripts de criação de diretórios
2. Arquivos `.tex` compiláveis
3. Bibliografia com pelo menos 3 referências válidas
4. Makefile ou script de compilação LaTeX

---

## Validação

```bash
cd papers/sbc_article
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex

# Deve gerar main.pdf sem erros
```
