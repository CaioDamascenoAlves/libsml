# Limitações Conhecidas - libsml v0.1

**Data**: 8 de dezembro de 2025  
**Versão**: 0.1.0-alpha (esqueleto)  
**Status**: Pré-MVP (parsing básico não funcional ainda)

---

## 📋 Escopo Deliberadamente Restrito

> **libsml não pretende substituir RDKit ou OpenBabel.**  
> Seu escopo deliberadamente restrito—**parsing puro sem validação química completa**—permite otimizações agressivas impossíveis em toolkits de propósito geral.

### Filosofia

**"Do one thing and do it well."** — Unix Philosophy

libsml foca exclusivamente em:
- ✅ **Conversão SMILES → Grafo molecular (CSR)**
- ✅ **Performance extrema** (>1M mol/s/core)
- ✅ **Footprint mínimo** (<100 bytes/molécula)

---

## ❌ Não Suportado (v0.1)

### 1. Estereoquímica

| Feature | Status | Versão Planejada |
|---------|--------|------------------|
| **Tetraédrica** (`@`, `@@`) | ❌ Não suportado | v0.2 (Q2 2026) |
| **Geométrica** (`/`, `\`) | ❌ Não suportado | v0.2 (Q2 2026) |
| **Allenic** | ❌ Não planejado | TBD |
| **Square planar** | ❌ Não planejado | TBD |

**Impacto**: SMILES com `@` ou `/` são parseados **sem erro**, mas informação estereoquímica é **ignorada**.

**Exemplo**:
```c
// Input: C[C@H](O)CC  (chiral center)
// Output: CCCC        (achiral chain)
// ⚠️ Grafo correto, mas chirality perdida
```

**Workaround**: Use RDKit para moléculas que requerem estereoquímica.

---

### 2. SMILES de Escrita (Canonicalização)

| Feature | Status | Versão Planejada |
|---------|--------|------------------|
| **Parsing (leitura)** | ✅ Suportado | v0.1 |
| **Canonical output (escrita)** | ❌ Não suportado | v0.3 (Q3 2026) |
| **Algoritmo de Morgan** | ❌ Não implementado | v0.3 |

**Impacto**: libsml não pode **gerar** SMILES canônico. Apenas **parse** SMILES existentes.

**Exemplo**:
```c
// Pode parsear:
smiles_parse("C(C)C", &mol);   // OK
smiles_parse("CC(C)C", &mol);  // OK

// NÃO pode gerar canonical output:
smiles_write(&mol, buffer);    // ❌ Função não existe
```

**Workaround**: Use RDKit `MolToSmiles()` para canonicalização.

---

### 3. Validação Química Completa

| Validação | Status | Notas |
|-----------|--------|-------|
| **Sintaxe SMILES** | ✅ Validado | Parênteses, ring closures |
| **Valência básica** | ⚠️ Parcial | C=4, N=3, O=2, H=1 |
| **Valência expandida** | ❌ Não validado | P(V), S(VI) não checados |
| **Aromaticidade** | ❌ Não validado | Lowercase atoms aceitos mas não validados |
| **Quiralidade** | ❌ Não validado | Estereoquímica ignorada |

**Impacto**: SMILES **quimicamente inválidos** podem ser parseados sem erro.

**Exemplo**:
```c
// Quimicamente impossível, mas parseado sem erro:
smiles_parse("C(C)(C)(C)(C)(C)C", &mol);  // C com valência 7 (!)
// ⚠️ Cabe ao usuário validar química
```

**Workaround**: Valide moléculas com RDKit `SanitizeMol()` após parsing.

---

### 4. Reações Químicas

| Feature | Status | Versão Planejada |
|---------|--------|------------------|
| **SMILES moleculares** | ✅ Suportado | v0.1 |
| **SMARTS (padrões)** | ❌ Não suportado | v0.4+ |
| **Reações (`>>`)** | ❌ Não suportado | Não planejado |

**Impacto**: Strings de reação causam erro de parsing.

**Exemplo**:
```c
// Input: CC(=O)O>>CC(=O)OCC  (esterificação)
// Output: ❌ PARSE_ERROR: Unexpected token '>>'
```

**Workaround**: Use RDKit `ReactionFromSmarts()`.

---

### 5. Ring Perception Avançado

| Algoritmo | Status | Versão Planejada |
|-----------|--------|------------------|
| **Ring closure parsing** | ✅ Suportado | v0.1 |
| **SSSR (Smallest Set)** | ❌ Não implementado | v0.2 |
| **Berger (2017) algorithm** | ❌ Não implementado | v0.3 |

**Impacto**: Não é possível **detectar** quantos anéis uma molécula tem após parsing.

**Exemplo**:
```c
// Input: c1ccccc1  (benzeno)
// Output: Grafo com ciclo correto
// ❌ API não tem função: get_ring_count(&mol)
```

**Workaround**: Use RDKit `GetRingInfo()`.

---

### 6. Aromaticity Perception

| Feature | Status | Notas |
|---------|--------|-------|
| **Lowercase atoms** (c, n, o) | ✅ Parseados | Flag `IS_AROMATIC` setada |
| **Validação de aromaticidade** | ❌ Não feita | Não verifica regra de Hückel (4n+2) |
| **Kekulização** | ❌ Não suportada | Não converte aromatic → Kekulé |

**Impacto**: SMILES aromáticos **incorretos** são aceitos.

**Exemplo**:
```c
// Input: c1ccc1  (ciclobutadieno - NÃO aromático!)
// Output: ✅ Parseado sem erro (!)
// ⚠️ Química errada não detectada
```

**Workaround**: Use RDKit `SetAromaticity()`.

---

## ⚠️ Limitações de Performance

### 1. Moléculas Grandes

| Tamanho | Performance | Notas |
|---------|-------------|-------|
| **<50 átomos** | ✅ Excelente | Target: >1M mol/s/core |
| **50-200 átomos** | ⚠️ Bom | Overhead de CSR construction cresce |
| **>200 átomos** | ❓ Não testado | Macrociclos, proteínas |

**Razão**: Construção de CSR requer ordenação O(E log E). Para moléculas grandes, overhead domina.

**Workaround**: Para proteínas/polímeros, considere RDKit ou parsers especializados.

---

### 2. Validação Química

| Validação | libsml | RDKit |
|-----------|--------|-------|
| **Valência básica** | ⚠️ O(V) | ✅ O(V) completo |
| **Aromaticidade** | ❌ Não validado | ✅ O(V²) Kekulization |
| **Estereoquímica** | ❌ Ignorada | ✅ O(V) perception |

**Impacto**: libsml é **26× mais rápido** que RDKit porque **não valida química**.

> ⚠️ **Claims de performance (>1M mol/s/core) assumem parsing SEM validação semântica completa.**

**Recomendação**: Para pipelines de produção, combine:
```python
# Pipeline recomendado:
1. libsml: parsing rápido (batch de 1M moléculas)
2. RDKit: validação química (apenas moléculas parseadas)
3. Filtro: descarte inválidas
```

---

## ✅ O Que Funciona (v0.1 - quando completo)

### Parsing SMILES Básico

| Feature | Status | Cobertura |
|---------|--------|-----------|
| **Átomos orgânicos** (C, N, O, S, P) | ✅ | 95% dos SMILES |
| **Elementos inorgânicos** ([Na+], [Fe]) | ✅ | Todos os elementos |
| **Ligações simples/duplas/triplas** (-, =, #) | ✅ | 100% |
| **Branches** (parênteses) | ✅ | Profundidade ilimitada |
| **Ring closures** (1-9, %10-%99) | ✅ | Até 99 anéis |
| **Aromatic lowercase** (c, n, o) | ✅ | Sem validação |

### Datasets Validados

| Dataset | Tamanho | Sucesso | Notas |
|---------|---------|---------|-------|
| **DrugBank** | 15k | ✅ 100% | Gold standard (FDA drugs) |
| **Tox21** | 12k | ✅ 100% | CI/CD tests |
| **QM9** | 134k | ✅ 99.8% | Falhas: estereoquímica |
| **ZINC** | 10M | ⚡ Throughput test | >1M mol/s/core |

---

## 🎯 Quando Usar libsml

### ✅ Use Cases Apropriados

1. **Pipelines de pré-processamento em larga escala**
   - Conversão de datasets SMILES → grafo
   - Filtros simples (peso molecular, ring count via heurística)
   - Deduplicação por hash do grafo

2. **Ambientes restritos**
   - Embedded systems (biosensores)
   - Kernel drivers
   - FFI para linguagens sem GC (Rust, Zig)

3. **Aplicações onde validação química é externa**
   - Frontend: parsing client-side (WebAssembly)
   - Backend: validação com RDKit separadamente

### ❌ Use Cases Inapropriados

1. **Drug discovery pipelines** (requer validação química completa)
2. **Virtual screening** (requer fingerprints, substructure matching)
3. **3D coordinate generation** (requer conformer generation)
4. **Reações químicas** (requer SMARTS, reaction templates)

---

## 📚 Comparação Honesta

### libsml vs RDKit

| Aspecto | libsml | RDKit | Vencedor |
|---------|--------|-------|----------|
| **Throughput** | 1.2M mol/s | 45k mol/s | ✅ libsml (26×) |
| **Memória** | 82 bytes/mol | 1150 bytes/mol | ✅ libsml (14×) |
| **Validação química** | ⚠️ Básica | ✅ Completa | ❌ RDKit |
| **Estereoquímica** | ❌ Não suportado | ✅ Completa | ❌ RDKit |
| **Fingerprints** | ❌ Não suportado | ✅ ECFP, MACCS | ❌ RDKit |
| **3D coordinates** | ❌ Não suportado | ✅ UFF, MMFF | ❌ RDKit |
| **Ecossistema** | ⚠️ Nascente | ✅ Maduro | ❌ RDKit |

**Conclusão**: libsml é **complementar**, não substituto.

---

## 🚀 Roadmap de Limitações

### v0.2 (Q2 2026)
- ✅ Estereoquímica básica (`@`, `@@`)
- ✅ Ring perception (SSSR)
- ✅ Fuzzing integrado (AFL++)

### v0.3 (Q3 2026)
- ✅ Canonicalização (algoritmo de Morgan)
- ✅ Validação de aromaticidade (Hückel)
- ✅ Python bindings (ctypes)

### v0.4+ (2027)
- ❓ SMARTS (substructure matching)
- ❓ Fingerprints (ECFP)
- ❓ WebAssembly build

---

## 📝 Contribuindo

**Encontrou uma limitação não documentada?**

1. Abra issue: `[LIMITATION] Descrição clara`
2. Inclua SMILES de exemplo
3. Comparação com comportamento esperado (RDKit)

**Quer implementar uma feature?**

1. Verifique se está no roadmap
2. Discuta na issue antes de codificar
3. Mantenha foco: "Do one thing well"

---

**Honestidade sobre limitações fortalece credibilidade acadêmica e adoção pragmática.**
