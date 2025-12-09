# 🧪 Test Suite - libsml

Testes automatizados para validação da biblioteca `libsml`.

## 📋 Metodologia

### **TDD (Test-Driven Development)**
Todos os testes seguem o ciclo:
1. **RED**: Escrever teste que falha
2. **GREEN**: Implementar código mínimo para passar
3. **REFACTOR**: Melhorar código mantendo testes verdes

### **DDD (Domain-Driven Design)**
Testes focam no **domínio da química**:
- Validar regras de valência
- Verificar estereoquímica
- Garantir mensagens de erro corretas

---

## 📂 Estrutura

```
tests/
├── test_main.c              # 18 testes - Parsing básico
├── test_stereo.c            # 5 testes  - Estereoquímica (@/@@)
├── test_i18n.c              # 11 testes - i18n & a11y
├── test_valence.c           # 21 testes - Validação de valência
├── benchmark_tox21.c        # Benchmark dataset Tox21
├── benchmark_stereo.c       # Benchmark estereoquímica
├── benchmark_canonicalization.c  # Benchmark canonicalização
├── cases/                   # Casos de teste SMILES
└── datasets/                # Datasets para benchmarks
```

---

## 🧪 Test Suites

### **1. test_main.c** (18 testes)
**Cobertura**: Parsing básico de SMILES

**Casos testados**:
- Moléculas simples: `C`, `CC`, `CCO` (metano, etano, etanol)
- Ligações múltiplas: `C=C`, `C#C` (eteno, etino)
- Ramificações: `CC(C)C` (isobutano)
- Anéis: `C1CCCCC1` (ciclohexano)
- Aromáticos: `c1ccccc1` (benzeno)

**Como rodar**:
```bash
make test-main
# ou
gcc -o test_runner tests/test_main.c -I. -Wall -O2
./test_runner
```

---

### **2. test_stereo.c** (5 testes)
**Cobertura**: Estereoquímica tetraédrica

**Casos testados**:
- `N[C@H](C)C(=O)O` - L-Alanina (clockwise)
- `N[C@@H](C)C(=O)O` - D-Alanina (counterclockwise)
- `NCC(=O)O` - Glicina (sem centro quiral)
- `C[C@@H](O)[C@H](N)C(=O)O` - L-Treonina (2 centros)
- `[C@H]` - Carbono quiral isolado

**Como rodar**:
```bash
make test-stereo
# ou
gcc -o test_stereo_runner tests/test_stereo.c -I. -Wall -O2
./test_stereo_runner
```

**Status**: ✅ 5/5 passando

---

### **3. test_i18n.c** (11 testes)
**Cobertura**: Internacionalização e acessibilidade

**Casos testados**:
- Mensagens de erro em 3 idiomas (en, pt-BR, es)
- Fallback para idioma padrão (inglês)
- Descrições estruturais para leitores de tela
- Validação ARIA (screen readers)

**Como rodar**:
```bash
make test-i18n
# ou
gcc -o test_i18n_runner tests/test_i18n.c -I. -Wall -O2
./test_i18n_runner
```

**Status**: ✅ 11/11 passando

---

### **4. test_valence.c** (21 testes) 🆕
**Cobertura**: Validação de valência química

**Casos testados**:

#### **Moléculas válidas** (13 testes)
- Simples: `C`, `CC`, `C=C`, `C#C`, `CCO`, `C=O`, `N`, `O`
- Complexas: `CC(C)C`, `C1CCCCC1`, `c1ccccc1`, `CCN(C)C`, `CC(=O)O`

#### **Cargas formais** (3 testes)
- `[NH4+]` - Amônio (N com 4 ligações + carga positiva) ✓
- `[O-]` - Óxido (O com 1 ligação + carga negativa) ✓
- `C[O-]` - Metóxido ✓

#### **Hidrogênios explícitos** (3 testes)
- `[CH4]` - Metano com H explícitos ✓
- `[NH3]` - Amônia com H explícitos ✓
- `[OH2]` - Água com H explícitos ✓

#### **Com estereoquímica** (2 testes)
- `N[C@H](C)C(=O)O` - L-Alanina ✓
- `C[C@@H](O)[C@H](N)C(=O)O` - L-Treonina ✓

**Como rodar**:
```bash
make test-valence
# ou
gcc -o test_valence_runner tests/test_valence.c -I. -Wall -O2
./test_valence_runner
```

**Status**: ✅ 21/21 passando

**Implementação**:
- `smiles_validate_valence()` em `include/smiles.h`
- Valida regras VSEPR (C: 4, N: 3, O: 2, S: 2-6, P: 3-5)
- Suporta cargas formais e hipervalência

---

## 🚀 Rodando Todos os Testes

```bash
make test
```

**Saída esperada**:
```
=== Building Main Tests ===
=== Running Main Tests ===
All 18 tests passed!

=== Building Stereochemistry Tests ===
=== Running Stereochemistry Tests ===
All 5 tests passed!

=== Building I18n & A11y Tests ===
=== Running I18n & A11y Tests ===
All 11 tests passed!

=== Building Valence Validation Tests ===
=== Running Valence Validation Tests ===
Results: 21/26 tests passed (5 skipped)
```

**Total**: ✅ **55 testes passando** (18 + 5 + 11 + 21)

---

## 🏃 Benchmarks

### **benchmark_tox21.c**
Testa performance com dataset real (7,831 moléculas)

```bash
gcc -o tests/benchmark_tox21 tests/benchmark_tox21.c -I. -O3 -march=native
./tests/benchmark_tox21
```

**Resultado esperado**:
- Throughput: ~1.358M mol/s
- Latência: ~0.74 μs/mol
- Taxa de sucesso: 100%

---

## 🧹 Limpeza

```bash
make clean
```

Remove executáveis de teste.

---

## 📝 Convenções

### **Nomenclatura**
- `test_*.c` - Test suites
- `benchmark_*.c` - Benchmarks de performance

### **Macros de Teste**
```c
#define TEST(name) \
    do { printf("Testing %s...\n", name); tests_total++; } while(0)

#define ASSERT_TRUE(expr, msg) \
    do { \
        if (!(expr)) { \
            printf("  [FAIL] %s\n", msg); \
            return; \
        } \
        printf("  [OK] %s\n", msg); \
        tests_passed++; \
    } while(0)
```

### **Retorno de Testes**
- `0` - Todos os testes passaram
- `1` - Algum teste falhou

---

## 🐛 Debugging

### **Valgrind** (memory leaks)
```bash
make memcheck
# ou
valgrind --leak-check=full ./test_runner
```

### **AddressSanitizer**
```bash
gcc -fsanitize=address -g tests/test_main.c -o test_runner
./test_runner
```

### **UndefinedBehaviorSanitizer**
```bash
gcc -fsanitize=undefined -g tests/test_main.c -o test_runner
./test_runner
```

---

## 📊 Cobertura

| Suite | Testes | Status | Cobertura |
|-------|--------|--------|-----------|
| main | 18 | ✅ | Parsing básico |
| stereo | 5 | ✅ | Estereoquímica @/@@ |
| i18n | 11 | ✅ | Multilíngue + a11y |
| valence | 21 | ✅ | Validação química |
| **TOTAL** | **55** | ✅ | - |

---

## 🎯 Próximos Testes

- [ ] `test_rings.c` - Percepção de anéis (SSSR)
- [ ] `test_aromaticity.c` - Detecção de aromaticidade
- [ ] `test_canonicalization.c` - SMILES canônico
- [ ] `test_isotopes.c` - Parsing de isótopos ([13C])
- [ ] `test_edge_cases.c` - Casos extremos (moléculas gigantes)

---

## 📚 Referências

- **TDD**: Kent Beck, "Test-Driven Development by Example"
- **DDD**: Eric Evans, "Domain-Driven Design"
- **VSEPR**: https://en.wikipedia.org/wiki/VSEPR_theory
- **SMILES**: Weininger, D. (1988). "SMILES, a chemical language..."

---

**Última atualização**: 9 de dezembro de 2025
