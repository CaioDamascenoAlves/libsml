# Instruções para Compilação LaTeX

## 📂 Estrutura

```
papers/
├── sbc_article/    # Artigo para conferências SBC (7 páginas)
├── thesis/         # Tese completa (26 páginas)
├── bib/            # Bibliografia centralizada
├── build/          # Arquivos temporários
└── template/       # Templates oficiais
```

## 🔨 Compilação Rápida

### Artigo SBC
```bash
cd papers/sbc_article
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```
**Saída**: `main.pdf` (7 páginas, ~143KB)

### Tese
```bash
cd papers/thesis
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```
**Saída**: `main.pdf` (26 páginas, ~173KB)

## 📝 Workflow de 4 Passes

LaTeX requer múltiplas compilações para resolver todas as referências:

1. **1ª Pass (pdflatex)**: Gera `.aux` com lista de citações
2. **2ª Pass (bibtex)**: Processa bibliografia e gera `.bbl`
3. **3ª Pass (pdflatex)**: Integra bibliografia no documento
4. **4ª Pass (pdflatex)**: Resolve referências cruzadas finais

## ⚙️ Opções de Compilação

### Modo Draft (mais rápido)
```bash
pdflatex -draftmode main.tex
```

### Com SyncTeX (sincronização editor-PDF)
```bash
pdflatex -synctex=1 main.tex
```

### Modo Non-Stop (não para em erros)
```bash
pdflatex -interaction=nonstopmode main.tex
```

## 🧹 Limpeza

### Remover arquivos temporários
```bash
# Vai para build/
rm -f *.aux *.bbl *.blg *.log *.out *.toc

# PowerShell
Remove-Item -Force *.aux,*.bbl,*.blg,*.log,*.out,*.toc
```

### Recompilar do zero
```bash
cd papers/sbc_article
rm -f *.aux *.bbl *.blg *.log
pdflatex main.tex && bibtex main && pdflatex main.tex && pdflatex main.tex
```

## 🐛 Troubleshooting

### Erro: "Undefined references"
**Solução**: Execute mais uma vez `pdflatex main.tex`

### Erro: "Citation X on page Y undefined"
**Solução**: 
1. Verifique se a referência existe em `bib/references.bib`
2. Execute `bibtex main`
3. Execute `pdflatex main.tex` duas vezes

### Erro: "File not found"
**Solução**:
- Para `sbc-template.sty`: Certifique-se de que está em `sbc_article/`
- Para arquivos `.bib`: Use caminho relativo `../bib/references`

### Avisos "Overfull/Underfull hbox"
**Não são erros críticos**: Apenas avisos de hifenização
- Causados por palavras longas técnicas
- Podem ser ignorados ou corrigidos manualmente com `\-` (hifenização sugerida)

## 📚 Bibliografia

### Arquivo Central
Todas as referências estão em: `papers/bib/references.bib`

### Adicionar Nova Referência
1. Edite `bib/references.bib`
2. Adicione entrada BibTeX:
```bibtex
@article{autor2025,
  title={Título do Artigo},
  author={Nome do Autor},
  journal={Nome da Revista},
  year={2025}
}
```
3. Cite no texto: `\cite{autor2025}`
4. Recompile com BibTeX

## 🎯 VS Code LaTeX Workshop

### Compilação Automática
Se você usa LaTeX Workshop no VS Code:
1. Abra `main.tex`
2. Pressione `Ctrl+Alt+B` (Build)
3. Ou salve o arquivo (auto-build)

### Visualizar PDF
- `Ctrl+Alt+V` - Abre PDF em aba VS Code
- Sincronização bidirecional: Clique no PDF para ir ao código fonte

## 📋 Checklist Pré-Submissão

Antes de submeter artigo/tese:

- [ ] Compilação sem erros (apenas warnings Overfull são ok)
- [ ] Todas as citações resolvidas (sem "undefined")
- [ ] Bibliografia formatada corretamente
- [ ] Figuras/tabelas numeradas
- [ ] Referências cruzadas funcionando
- [ ] PDF gerado com tamanho razoável (<5MB)
- [ ] Metadata do PDF correta (autor, título)

## 📊 Arquivos Gerados

| Arquivo | Descrição | Versionar? |
|---------|-----------|------------|
| `main.pdf` | PDF final | ✅ Sim |
| `main.tex` | Fonte LaTeX | ✅ Sim |
| `*.aux` | Auxiliares | ❌ Não (em build/) |
| `*.bbl` | Bibliografia processada | ❌ Não (em build/) |
| `*.log` | Logs | ❌ Não (em build/) |

---

**Nota**: Arquivos temporários são automaticamente movidos para `papers/build/` após compilação.

**Última atualização**: 8 de dezembro de 2025
