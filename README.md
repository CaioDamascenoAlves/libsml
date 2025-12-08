# libsml 🧪

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Build Status](https://img.shields.io/badge/build-skeleton-orange.svg)]()
[![C Standard](https://img.shields.io/badge/C-C99-blue.svg)]()

> ⚠️ **Status**: Esqueleto (~270 LoC). Parser não funcional para SMILES reais ainda.  
> 📖 Veja [LIMITATIONS.md](LIMITATIONS.md) e [docs/CRITICAL_ISSUES.md](docs/CRITICAL_ISSUES.md)

Uma biblioteca minimalista em C puro para parsing de notação SMILES com foco em **performance extrema** e **footprint mínimo**.

## 🎯 O Que É?

`libsml` é uma implementação data-oriented de parser SMILES (Simplified Molecular Input Line Entry System), projetada para:

- **Header-only** (estilo stb): zero build system
- **Zero dependências**: C99 puro + stdlib
- **Performance**: >1M mol/s/core (target)
- **Footprint mínimo**: <100 bytes/molécula
- **Escopo restrito**: Parsing puro (sem validação química completa)

### 🎓 Filosofia

> *"libsml não pretende substituir RDKit. Seu escopo deliberadamente restrito—parsing puro—permite otimizações agressivas impossíveis em toolkits de propósito geral."*

**Complementar**, não competidor.

## ⚠️ Limitações Conhecidas (v0.1)

| Feature | Status | Workaround |
|---------|--------|------------|
| **Parsing básico** (C, N, O, ligações) | ⏳ Em desenvolvimento | N/A |
| **Estereoquímica** (@, /) | ❌ Não suportado | Use RDKit |
| **Canonicalização** (escrita) | ❌ Não suportado | Use RDKit `MolToSmiles()` |
| **Validação química** | ⚠️ Básica | Valide com RDKit `SanitizeMol()` |
| **Aromaticity perception** | ❌ Não validado | Use RDKit `SetAromaticity()` |

📄 **Ver documento completo**: [LIMITATIONS.md](LIMITATIONS.md)

## 🚨 Issues Críticas Bloqueantes

| Issue | Status | Estimate |
|-------|--------|----------|
| [#1 Tokenizer inexistente](docs/CRITICAL_ISSUES.md#issue-1) | 🔴 BLOCKER | 3 dias |
| [#2 Parser sem estrutura](docs/CRITICAL_ISSUES.md#issue-2) | 🔴 BLOCKER | 5 dias |
| [#3 CSR não populado](docs/CRITICAL_ISSUES.md#issue-3) | 🔴 BLOCKER | 2 dias |
| [#4 Testes insuficientes](docs/CRITICAL_ISSUES.md#issue-4) | 🟠 HIGH | 2 dias |

📄 **Ver análise completa**: [docs/CRITICAL_ISSUES.md](docs/CRITICAL_ISSUES.md)

## 🚀 Quickstart (Quando Funcionar)

```c
#define LIBSML_IMPLEMENTATION
#include "libsml.h"

int main() {
    MolGraph mol;
    
    // ⚠️ Atualmente não funciona para SMILES reais
    if (smiles_parse("CCO", &mol) == 0) {  // Etanol
        printf("Átomos: %d\n", mol.num_atoms);
        printf("Ligações: %d\n", mol.num_edges);
        smiles_free(&mol);
    }
    
    return 0;
}
```

## 📦 Instalação

```bash
# Clone
git clone https://github.com/caio-damasceno/libsml.git
cd libsml

# Build (quando implementado)
make
make test

# Copy header para seu projeto
cp src/libsml.h seu-projeto/
```

## 🏗️ Estrutura do Projeto

```
libsml/
├── src/               # Parser SMILES (~270 LoC esqueleto)
│   └── libsml.h       # Header-only implementation
├── tests/             # Testes (3 triviais atualmente)
│   ├── test_basic.c
│   └── data/          # Datasets (Tox21, DrugBank - futuro)
├── docs/              # Documentação técnica
│   ├── TECHNICAL_ANALYSIS.md    # 📊 Análise crítica de design
│   ├── CRITICAL_ISSUES.md       # 🚨 4 issues bloqueantes
│   ├── benchmarks/datasets.md   # 📚 8 datasets benchmark
│   └── governance/              # Diretrizes AI/projeto
├── papers/            # 📄 Publicações acadêmicas (LaTeX)
│   ├── sbc_article/   # Artigo SBC (7 páginas)
│   ├── thesis/        # Tese (26 páginas)
│   └── bib/           # Bibliografia (43 refs)
├── LIMITATIONS.md     # ⚠️ Limitações documentadas
├── TODO.md            # 🎯 Roadmap priorizado (2 semanas → 3 meses)
└── README.md          # Este arquivo
```

## 📊 Análise Técnica

### ✅ Pontos Fortes da Arquitetura

1. **CSR (Compressed Sparse Row)**: Escolha tecnicamente sólida
   - Grafos moleculares são esparsos (grau médio ~2-4)
   - Complexidade espacial: O(V + E) vs O(V²)
   - Localidade de cache: acesso sequencial

2. **Header-only**: Pragmático para nicho
   - Elimina build systems
   - Facilita embedding
   - Ideal para FFI (Rust, Zig)

3. **Data-Oriented Design**: Performance teórica sólida
   - ChemCore (Rust) demonstra ~500k mol/s
   - C com SIMD pode superar 1M mol/s

### ⚠️ Riscos Identificados

1. **Validação química**: Claims de >1M mol/s assumem **parsing sem validação semântica completa**
2. **Moléculas grandes**: Ring perception (SSSR) é O(V²) - performance para macrociclos não caracterizada
3. **Scope creep**: Tentação de adicionar features (fingerprints, 3D) que diluem foco

📄 **Ver análise completa**: [docs/TECHNICAL_ANALYSIS.md](docs/TECHNICAL_ANALYSIS.md)

## 🎯 Roadmap

### 🔴 PRIORIDADE 1 - MVP (2 semanas)

- [ ] **DFA Tokenizer** (3d): Suporte a `Cl`, `Br`, `[nH]`
- [ ] **Recursive Descent Parser** (5d): Branches `()`, rings `1-9`
- [ ] **CSR Population** (2d): Preencher arrays corretamente
- [ ] **Integration Tests** (2d): Tox21 subset (100 moléculas)

### ⚡ PRIORIDADE 2 - Validação (1 mês)

- [ ] Benchmark QM9 (134k): throughput, latência, memória
- [ ] Comparação RDKit (mesmo hardware, flags)
- [ ] Fuzzing (AFL++) para robustez
- [ ] Documentar limitações (`LIMITATIONS.md`)

### 🚀 PRIORIDADE 3 - Adoção (3 meses)

- [ ] Python bindings (ctypes/cffi)
- [ ] WebAssembly build
- [ ] Estereoquímica básica (@, @@)
- [ ] Canonicalização (algoritmo de Morgan)

📄 **Ver roadmap completo**: [TODO.md](TODO.md)

## 📚 Comparação com Estado da Arte

| Feature | libsml | RDKit | ChemCore (Rust) |
|---------|--------|-------|-----------------|
| **Throughput** | 🎯 1.2M mol/s (target) | 45k mol/s | 500k mol/s |
| **Memória** | 🎯 82 bytes/mol (target) | 1150 bytes/mol | ~200 bytes/mol |
| **Validação química** | ⚠️ Básica | ✅ Completa | ⚠️ Parcial |
| **Estereoquímica** | ❌ v0.1 | ✅ Completa | ✅ Completa |
| **Fingerprints** | ❌ Não planejado | ✅ ECFP, MACCS | ✅ ECFP |
| **3D coords** | ❌ Não planejado | ✅ UFF, MMFF | ❌ Não |
| **Dependências** | ✅ Zero | ❌ Boost (~100MB) | ✅ Zero |
| **Linguagem** | C99 | C++17 | Rust |

**Conclusão**: libsml é **complementar** para pipelines batch que precisam apenas parsing rápido.

## 🎓 Publicações Acadêmicas

### Artigo SBC (7 páginas)
- **Título**: libsml: Uma Biblioteca Minimalista em C para Parsing de Notação SMILES
- **Autor**: Caio Damasceno Alves
- **Status**: ✅ Compilado, pronto para revisão
- **Conferências-alvo**: SBBD, SBAC-PAD, WSCAD

### Tese (26 páginas)
- **Título**: Architectural Foundations for High-Performance Molecular Graph Parsing
- **Capítulos completos**: Introdução, Literatura (34p), Teoria
- **Pendente**: Experimentos, Resultados, Conclusão

📄 **Ver papers**: [papers/README.md](papers/README.md)

## 🤝 Contribuindo

### Issues Prioritárias

Veja [docs/CRITICAL_ISSUES.md](docs/CRITICAL_ISSUES.md) para issues bloqueantes.

### Workflow

1. Fork + clone
2. Branch: `git checkout -b fix/issue-N`
3. Implementar + unit tests
4. CI local: `make test && make valgrind`
5. PR: "Fixes #N: Descrição"

### Diretrizes

- **Foco em parsing**: Não adicione features fora do escopo
- **Performance first**: Profile antes de otimizar
- **Honestidade**: Documente limitações claramente

## 📄 Licença

MIT License - veja [LICENSE](LICENSE)

## 🔗 Links

- 📖 **Análise Técnica**: [docs/TECHNICAL_ANALYSIS.md](docs/TECHNICAL_ANALYSIS.md)
- 🚨 **Issues Críticas**: [docs/CRITICAL_ISSUES.md](docs/CRITICAL_ISSUES.md)
- ⚠️ **Limitações**: [LIMITATIONS.md](LIMITATIONS.md)
- 🎯 **Roadmap**: [TODO.md](TODO.md)
- 📚 **Datasets Benchmark**: [docs/benchmarks/datasets.md](docs/benchmarks/datasets.md)
- 📄 **Papers**: [papers/README.md](papers/README.md)

---

**Status**: 🟠 Desenvolvimento inicial - Esqueleto não funcional  
**Autor**: Caio Damasceno Alves  
**Última atualização**: 8 de dezembro de 2025
```

## 📚 Documentação

Visite a [documentação completa](./docs) para:
- Arquitetura do parser
- Especificação SMILES suportada
- Benchmarks vs RDKit

## 🤝 Contribuindo

Contribuições são bem-vindas! Veja:
- [CONTRIBUTING.md](./CONTRIBUTING.md) - Guia de contribuição
- [GOVERNANCE.md](./GOVERNANCE.md) - Governança e diretrizes para IA
- [TODO.md](./TODO.md) - Roadmap do projeto

## 🤖 Usando Agentes IA

Este projeto possui prompts padronizados para agentes CLI em `tools/agents/prompts/`.

Configure o system prompt global:
```
ROLE: Senior Computer Science Researcher & Systems Architect.
TONE: Formal, Academic, Pragmatic, Extremely Technical. NO EMOJIS.
CODE: Standard C99/ANSI C only.
```

Veja [GOVERNANCE.md](./GOVERNANCE.md) para detalhes completos.

## 📄 Licença

MIT License - veja [LICENSE](./LICENSE) para detalhes.

## 🔬 Referências

- [OpenSMILES Specification](http://opensmiles.org/)
- Weininger, D. (1988). "SMILES, a chemical language"

---

**Status**: 🚧 Em desenvolvimento ativo
