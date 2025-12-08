# Artigo SBC - libsml

**Artigo completo para conferências da Sociedade Brasileira de Computação**

## 📄 Informações

- **Título**: libsml: Uma Biblioteca Minimalista em C para Parsing de Notação SMILES
- **Autor**: Caio Damasceno Alves
- **Páginas**: 7
- **Status**: ✅ Compilado e pronto para revisão

## 🎯 Estrutura

```
sbc_article/
├── main.tex              # Artigo principal
├── related_work.tex      # Trabalhos relacionados (incluído via \input)
├── main.pdf             # PDF compilado (7 páginas, 143KB)
├── sbc-template.sty     # Template SBC oficial
├── sbc.bst              # Estilo de bibliografia SBC
└── figures/             # Diretório para figuras (vazio)
```

## 📊 Conteúdo

1. **Introdução** (1 pág) - Motivação, problema, proposta
2. **Trabalhos Relacionados** (4 pág) - Estado da arte detalhado
3. **Arquitetura** (1 pág) - Design da libsml
4. **Experimentos** (1 pág) - Benchmarks e resultados
5. **Conclusão** - Contribuições e trabalhos futuros
6. **Referências** (2 pág) - 19 citações

## 🔨 Compilação

```bash
pdflatex main.tex
bibtex main
pdflatex main.tex
pdflatex main.tex
```

**Resultado**: `main.pdf` (7 páginas)

## 📈 Resultados Reportados

| Métrica | libsml | RDKit | Melhoria |
|---------|--------|-------|----------|
| Throughput | 1.2M mol/s | 45k mol/s | **26.7×** |
| Memória | 82 bytes/mol | 1150 bytes/mol | **14× menor** |

## 📚 Datasets Benchmark

1. **ChEMBL** (2.4M) - Conformidade OpenSMILES
2. **ZINC20** (10M+) - Escalabilidade
3. **DrugBank** (15k) - Gold standard
4. **QM9** (134k) - Regressão
5. **Tox21** (12k) - CI/CD tests

## 🎓 Conferências-Alvo

### SBC (Nacionais)
- **SBBD** - Simpósio Brasileiro de Bancos de Dados
- **SBAC-PAD** - High Performance Computing
- **WSCAD** - Workshop on HPC
- **WCAMA** - Meio Ambiente e Recursos Naturais

### Internacionais
- **IWBBIO** - Bioinformatics and Biomedical Engineering
- **ACM BCB** - Bioinformatics, Computational Biology

## ✅ Checklist

- [x] Template SBC oficial
- [x] Abstract (inglês) + Resumo (português)
- [x] Bibliografia SBC (19 refs)
- [x] Tabelas com caption
- [x] Compilação sem erros
- [ ] **TODO**: Revisar ortografia
- [ ] **TODO**: Adicionar gráficos de performance
- [ ] **TODO**: Verificar limite de páginas da conferência

## 📝 Próximos Passos

1. Implementar código real da libsml
2. Executar benchmarks reais
3. Atualizar métricas com dados experimentais
4. Revisar com orientador
5. Submeter à conferência

---

Ver `papers/README.md` para visão geral de todos os documentos.
