# Prompt 3: Pesquisador Bibliográfico

## Contexto
Use este prompt para transformar pesquisa técnica em texto acadêmico LaTeX pronto para publicação.

---

## Prompt Completo

```
Baseado no resumo de pesquisa "Architectural Foundations for High-Performance Molecular Graph Parsing" (fornecido anteriormente), escreva a seção "Trabalhos Relacionados" (Related Work) para o nosso artigo SBC.

REGRAS DE ESCRITA:
- Use LaTeX.
- Compare explicitamente nossa proposta com: RDKit, OpenBabel e DeepSMILES.
- Cite as limitações de memória e o overhead de C++ dessas ferramentas.
- Introduza a teoria de Autômatos Finitos como a solução para a performance.
- Mencione a escassez de bibliotecas que suportam Hipergrafos nativamente em C.

O texto deve ser contínuo, denso e direto, pronto para ser colado no arquivo `papers/sbc_article/related_work.tex`.
```

---

## Variações do Prompt

### Para Introdução
```
Escreva a seção de Introdução do artigo SBC sobre libsml. Foco em:
1. Motivação (performance crítica em drug discovery)
2. Gap da literatura (falta de parsers SMILES em C puro)
3. Nossa contribuição (parser O(n) com CSR graph)

Limite: 1 página. Estilo: acadêmico, objetivo.
```

### Para Metodologia
```
Documente o algoritmo de tokenização SMILES em LaTeX para a seção de Metodologia. Inclua:
- Pseudocódigo do DFA (Deterministic Finite Automaton)
- Tabela de transições de estados
- Análise de complexidade temporal e espacial

Use ambiente algorithmic do LaTeX.
```

### Para Resultados
```
Transforme os benchmarks de performance (fornecidos como CSV) em:
1. Tabela LaTeX formatada
2. Parágrafo de análise comparativa
3. Discussão sobre cache locality e overhead de alocação

Destaque onde libsml supera RDKit e onde ainda precisa melhorar.
```

---

## Quando Usar

- **Revisão de Literatura**: Após pesquisa bibliográfica
- **Análise de Resultados**: Após rodar benchmarks
- **Discussão Teórica**: Ao conectar implementação com teoria

---

## Output Esperado

Texto LaTeX compilável com:
- Citações corretas (`\cite{rdkit2006}`)
- Formatação ABNT/IEEE
- Tabelas e figuras referenciadas
- Linguagem acadêmica formal

---

## Workflow Recomendado

```bash
# 1. Faça a pesquisa (manual ou com IA)
perplexity "State of the art SMILES parsers performance comparison"

# 2. Salve output em arquivo temporário
cat research_output.txt

# 3. Invoque o agente
aider --message "Transforme este research output em seção Related Work LaTeX"

# 4. Cole no arquivo correto
# O agente já deve fazer isso automaticamente

# 5. Compile e valide
cd papers/sbc_article
pdflatex main.tex
```

---

## Checklist de Qualidade

- [ ] Todas as afirmações têm citação
- [ ] Números e estatísticas são precisos
- [ ] Não há linguagem coloquial
- [ ] Transições entre parágrafos são suaves
- [ ] Compila sem warnings LaTeX
