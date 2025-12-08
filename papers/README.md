# Papers Directory Structure

Este diretório contém todos os documentos acadêmicos do projeto libsml.

## 📁 Estrutura

```
papers/
├── bib/                    # Bibliografia centralizada
│   └── references.bib      # 43+ referências (SMILES, toolkits, datasets, etc.)
│
├── sbc_article/           # Artigo para conferências SBC
│   ├── main.tex           # Artigo completo (7 páginas)
│   ├── related_work.tex   # Trabalhos relacionados
│   ├── sbc-template.sty   # Template SBC oficial (incluído)
│   ├── main.pdf           # PDF compilado
│   └── README.md          # Documentação do artigo
│
├── thesis/                # Tese/dissertação completa
│   ├── main.tex           # Documento principal
│   ├── main.pdf           # PDF compilado (26 páginas)
│   └── chapters/          # Capítulos da tese
│       ├── literature.tex # Revisão de literatura (34 páginas)
│       └── methodology_datasets.tex  # Metodologia
│
├── build/                 # Arquivos temporários de compilação
│   ├── *.aux             # Arquivos auxiliares
│   ├── *.bbl             # Bibliografia processada
│   ├── *.blg             # Logs BibTeX
│   ├── *.log             # Logs LaTeX
│   ├── *.out             # Hyperref output
│   └── *.toc             # Tabelas de conteúdo
│
└── COMPILE.md            # Instruções de compilação
```

## 🎯 Arquivos Principais

| Arquivo | Descrição | Status |
|---------|-----------|--------|
| `sbc_article/main.pdf` | Artigo SBC (7 páginas) | ✅ Compilado |
| `thesis/main.pdf` | Tese completa (26 páginas) | ✅ Compilado |
| `bib/references.bib` | Bibliografia centralizada | ✅ 43 refs |

## 📝 Documentos

### 1. Artigo SBC (`sbc_article/`)
- **Título**: libsml: Uma Biblioteca Minimalista em C para Parsing de Notação SMILES
- **Páginas**: 7
- **Conferências-alvo**: SBBD, SBAC-PAD, WSCAD
- **Status**: ✅ Pronto para revisão

### 2. Tese (`thesis/`)
- **Título**: Architectural Foundations for High-Performance Molecular Graph Parsing
- **Páginas**: 26 (com literature review completo)
- **Status**: ✅ Em desenvolvimento
- **Capítulos**:
  - ✅ Introdução
  - ✅ Literatura (34 páginas standalone)
  - ✅ Fundamentos Teóricos
  - ⏳ Metodologia (parcial)
  - ⏳ Experimentos
  - ⏳ Conclusão

## 🔨 Compilação

### Artigo SBC
```bash
cd sbc_article
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```

### Tese
```bash
cd thesis
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```

**Nota**: Arquivos temporários (`.aux`, `.log`, `.bbl`, etc.) são automaticamente movidos para `build/` após compilação.

## 📚 Bibliografia

Arquivo único compartilhado: `bib/references.bib`

### Categorias
- **SMILES Core** (3): Weininger 1988/1989, OpenSMILES 2016
- **Toolkits** (2): RDKit, OpenBabel
- **Formal Language Theory** (2): Hopcroft, Dijkstra
- **Graph Theory** (3): CSR, Morgan, Berger
- **Performance** (2): ChemCore benchmarks
- **Hypergraphs** (2): Horvath, Molecular hypergraphs
- **Canonicalization** (3): Morgan, Schneider, O'Boyle
- **Datasets** (8): ChEMBL, ZINC, PubChem, DrugBank, QM9, BindingDB, GDB, Tox21

**Total**: 43 referências

## 🧹 Limpeza

### Remover arquivos temporários
```bash
# PowerShell
Remove-Item -Force build\*

# Bash
rm -rf build/*
```

### Recompilar tudo do zero
```bash
cd sbc_article
pdflatex main.tex && bibtex main && pdflatex main.tex && pdflatex main.tex

cd ../thesis
pdflatex main.tex && bibtex main && pdflatex main.tex && pdflatex main.tex
```

## 📊 Estatísticas

| Documento | Páginas | Refs | Tamanho |
|-----------|---------|------|---------|
| Artigo SBC | 7 | 19 | 143 KB |
| Tese | 26 | 35+ | 173 KB |
| **Total** | **33** | **43** | **316 KB** |

## 🎓 Próximos Passos

### Artigo SBC
1. [ ] Revisar gramática/ortografia
2. [ ] Adicionar gráficos de performance
3. [ ] Verificar limite de páginas da conferência
4. [ ] Submeter

### Tese
1. [ ] Completar capítulo de Metodologia
2. [ ] Escrever capítulo de Experimentos
3. [ ] Adicionar seção de Resultados
4. [ ] Escrever Conclusão
5. [ ] Revisão final

## 📋 Checklist de Qualidade

- [x] Bibliografia centralizada em `bib/`
- [x] Template SBC incluído em `sbc_article/`
- [x] Arquivos temporários separados em `build/`
- [x] READMEs em cada subdiretório
- [x] Compilação sem erros críticos
- [x] PDFs gerados e atualizados
- [ ] Revisão ortográfica completa
- [ ] Formatação consistente
- [ ] Figuras/tabelas numeradas

---

**Última atualização**: 8 de dezembro de 2025  
**Mantido por**: Caio Damasceno Alves
