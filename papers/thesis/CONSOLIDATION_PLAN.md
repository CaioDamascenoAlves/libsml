# Plano de Consolidacao da Documentacao

## Estado Atual: 13 arquivos .md

### Categoria A: Manter (Valor Academico Alto)
1. **GRAPH_ALGORITHMS_CODE_REFERENCE.md** (1.034 linhas)
   - Implementacoes C99 completas: PageRank, Betweenness, A*, Entropy
   - API documentada, testes unitarios, Makefile
   - Pronto para integracao em libsml

2. **GRAPH_ALGORITHMS_EXECUTIVE_SUMMARY.md** (300 linhas)
   - Mapa mental Algoritmo → Aplicacao Quimica
   - Top 10 insights, matriz de priorizacao
   - Plano de acao 6 meses + 3 papers

3. **GRAPH_ALGORITHMS_MOLECULAR_INSIGHTS.md** (1.196 linhas)
   - Analise tecnica profunda de centralidade, busca, GA
   - Pseudocodigo completo para cada algoritmo
   - Casos de uso praticos em drug design

4. **PEER_REVIEW_ANALYSIS.md**
   - Analise critica da tese
   - Identificacao de bias (123x speedup)
   - Recomendacoes para comparacao justa

5. **SSSR_ACADEMIC_CONTEXT.md**
   - Contexto academico do algoritmo SSSR
   - Referencias e citacoes
   - Justificativa teorica

6. **README.md**
   - Navegacao da pasta thesis

### Categoria B: Consolidar em RESEARCH_ARCHIVE.md
7. **RESEARCH_FINDINGS_PHASE1.md** → Secao "Phase 1 Findings"
8. **RESEARCH_FINDINGS_PHASE2.md** → Secao "Phase 2 Findings"
9. **LITERATURE_EXPANSION_PLAN.md** → Secao "Literature Strategy"

### Categoria C: Remover (Redundante/Temporario)
10. **EXECUTIVE_SUMMARY.md** - redundante com README.md e outros docs
11. **RESEARCH_COMPLETION_REPORT.md** - report de status, ja obsoleto
12. **TECHNICAL_DEEP_DIVE_2025.md** - overlap com GRAPH_ALGORITHMS
13. **CHANGES_VISUAL_GUIDE.md** - guia visual, pode usar git log

## Estrutura Proposta Final (6 arquivos)

```
papers/thesis/
├── README.md                                    # Navegacao
├── PEER_REVIEW_ANALYSIS.md                      # Analise critica
├── SSSR_ACADEMIC_CONTEXT.md                     # Contexto SSSR
├── RESEARCH_ARCHIVE.md                          # Consolidado
├── GRAPH_ALGORITHMS_EXECUTIVE_SUMMARY.md        # Resumo executivo
├── GRAPH_ALGORITHMS_MOLECULAR_INSIGHTS.md       # Analise tecnica
└── GRAPH_ALGORITHMS_CODE_REFERENCE.md           # Codigo C99
```

## Acoes

1. Criar RESEARCH_ARCHIVE.md consolidando:
   - LITERATURE_EXPANSION_PLAN.md
   - RESEARCH_FINDINGS_PHASE1.md
   - RESEARCH_FINDINGS_PHASE2.md

2. Remover 4 arquivos redundantes:
   - EXECUTIVE_SUMMARY.md
   - RESEARCH_COMPLETION_REPORT.md
   - TECHNICAL_DEEP_DIVE_2025.md
   - CHANGES_VISUAL_GUIDE.md

3. Atualizar README.md com estrutura limpa

Reducao: 13 → 7 arquivos (46% reducao)
