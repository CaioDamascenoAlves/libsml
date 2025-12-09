# 🎯 TRACKING: Missão i18n/a11y - libsml

**Data de Início**: 8 de dezembro de 2025  
**Objetivo**: Adicionar internacionalização e acessibilidade para competir em editais de fomento  
**Status**: 🟡 Em Progresso

---

## 📋 CHECKLIST DE IMPLEMENTAÇÃO

### FASE 1: Error Handling Enum-based ⬜ 0/5
- [ ] Criar `include/smiles_errors.h` com enum `SmilesError`
- [ ] Implementar `src/smiles_errors.c` com mensagens trilíngues
- [ ] Atualizar `include/smiles.h` para usar `SmilesError`
- [ ] Adicionar função `smiles_strerror(error, lang)`
- [ ] Adicionar função `smiles_format_error()` com contexto

**Critério de Sucesso**: Compilar sem warnings, zero strings hardcoded

---

### FASE 2: Descrições Semânticas (Acessibilidade) ⬜ 0/4
- [ ] Criar `include/smiles_describe.h`
- [ ] Implementar `src/smiles_describe.c`
- [ ] Função `smiles_describe_structure()` funcional
- [ ] Suporte para 3 idiomas (en, pt-BR, es)

**Critério de Sucesso**: Benzeno descrito como "Anel aromático com 6 carbonos" em pt-BR

---

### FASE 3: Documentação Trilíngue ⬜ 0/6
- [ ] Configurar `docs/.vitepress/config.ts` com locales
- [ ] Criar estrutura `docs/pt-BR/` e `docs/es/`
- [ ] Escrever `docs/guide/accessibility.md`
- [ ] Traduzir para `docs/pt-BR/guide/acessibilidade.md`
- [ ] Traduzir para `docs/es/guide/accesibilidad.md`
- [ ] Atualizar `README.md` com features de acessibilidade

**Critério de Sucesso**: Site roda com `npm run docs:dev` em 3 idiomas

---

### FASE 4: Testes e Validação ⬜ 0/5
- [ ] Criar `tests/test_i18n.c`
- [ ] Testes para mensagens de erro trilíngues
- [ ] Testes para descrições semânticas trilíngues
- [ ] Atualizar `Makefile` com novos objetos
- [ ] `make test` && `make memcheck` passando

**Critério de Sucesso**: 100% dos testes passando, zero memory leaks

---

## 🚀 COMANDOS RÁPIDOS

```bash
# Status atual
git status

# Criar estrutura de arquivos
touch include/smiles_errors.h src/smiles_errors.c
touch include/smiles_describe.h src/smiles_describe.c
touch tests/test_i18n.c
mkdir -p docs/pt-BR/guide docs/es/guide

# Testar após implementação
make clean && make test

# Validar memória
make memcheck

# Commit parcial
git add include/smiles_errors.h src/smiles_errors.c
git commit -m "feat(i18n): Add enum-based error handling (PHASE 1)"
```

---

## 📊 PROGRESSO

| Fase | Status | Tempo Estimado | Arquivos Afetados |
|------|--------|----------------|-------------------|
| FASE 1 | ⬜ Pendente | 2-3 horas | 3 arquivos |
| FASE 2 | ⬜ Pendente | 2 horas | 2 arquivos |
| FASE 3 | ⬜ Pendente | 3-4 horas | 7 arquivos |
| FASE 4 | ⬜ Pendente | 1-2 horas | 2 arquivos |

**Tempo Total Estimado**: 8-11 horas de desenvolvimento

---

## 🎯 PRÓXIMA AÇÃO IMEDIATA

**Agora**: Copiar conteúdo de `CLI_AGENT_PROMPT.txt` e colar no agente CLI

**Comando para o agente**:
```
Implementar FASE 1 conforme especificação em CLI_AGENT_PROMPT.txt.
Começar criando include/smiles_errors.h com o enum SmilesError completo.
```

---

## 📝 NOTAS DE IMPLEMENTAÇÃO

### Decisões Técnicas
- **Por que enum em vez de gettext?** → Zero dependências, sem overhead runtime
- **Por que 3 idiomas?** → Cobertura máxima: América (en, pt, es) = maior mercado de funding
- **Por que descritor semântico?** → Feature única que RDKit não tem, destaque competitivo

### Riscos e Mitigações
- ⚠️ **Risco**: Quebrar API existente
  - **Mitigação**: Manter funções antigas, adicionar `_ex()` para novas
  
- ⚠️ **Risco**: Overhead de performance
  - **Mitigação**: Strings são estáticas, zero malloc, lookup O(1)

---

## 💰 IMPACTO EM EDITAIS

### FAPEMIG
**Critério**: "Promove inclusão digital e acessibilidade"
**Nossa resposta**: ✅ Primeira lib de quimioinformática com suporte a leitores de tela

### CNPq
**Critério**: "Divulgação científica em português"
**Nossa resposta**: ✅ Documentação completa em PT-BR + mensagens de erro didáticas

### Serrapilheira
**Critério**: "Impacto social da ciência"
**Nossa resposta**: ✅ Democratiza acesso à química computacional no Brasil

### CZI EOSS
**Critério**: "Essential tools for scientific research"
**Nossa resposta**: ✅ First-class accessibility for visually impaired researchers worldwide

---

## ✅ DEFINIÇÃO DE PRONTO

A missão estará **100% completa** quando:

1. ✅ Código compila sem warnings (`-Wall -Wextra -pedantic`)
2. ✅ Todos os testes passam (`make test`)
3. ✅ Zero memory leaks (`make memcheck`)
4. ✅ Documentação atualizada em 3 idiomas
5. ✅ README.md menciona features de acessibilidade
6. ✅ Commit com mensagem focada em funding
7. ✅ CI/CD ainda passando (se houver)

---

**Última Atualização**: 8 de dezembro de 2025, 23:45 BRT  
**Próxima Revisão**: Após conclusão da FASE 1
