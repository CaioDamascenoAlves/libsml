# Prompt 5: Gerador de Testes

## Contexto
Use este prompt para gerar casos de teste abrangentes seguindo metodologia TDD.

---

## Prompt Completo

```
Preciso de uma suíte de testes unitários para a seguinte função da libsml:

[COLE A ASSINATURA DA FUNÇÃO]

REQUISITOS:

1. CASOS DE TESTE:
   Gere pelo menos 8 casos cobrindo:
   - Happy path (entrada válida típica)
   - Edge cases (strings vazias, muito longas, caracteres no limite)
   - Error cases (sintaxe inválida, ponteiro NULL)
   - Performance cases (entrada grande para verificar O(n))

2. FRAMEWORK:
   Use a seguinte estrutura (compatível com nosso test_main.c):
   ```c
   void test_function_name_scenario() {
       // Arrange
       // Act
       // Assert
   }
   ```

3. DADOS DE TESTE:
   Para testes com moléculas SMILES, use exemplos reais:
   - CCO (etanol) - simples
   - c1ccccc1 (benzeno) - anéis
   - CC(C)C (isobutano) - ramificações
   - Moléculas inválidas para testes negativos

4. ASSERTIONS:
   Use assert() do C padrão. Imprima mensagens descritivas em caso de falha.

DIRETRIZES:
- Cada teste deve ser independente (sem estado compartilhado)
- Libere memória alocada (use valgrind para verificar)
- Testes devem executar em < 1ms cada (exceto performance tests)
```

---

## Variações

### Para Testes de Integração
```
Gere um teste de integração end-to-end que:
1. Parseia 100 moléculas de drugs.smi
2. Valida estrutura dos grafos gerados
3. Mede tempo total e memória usada
4. Compara com baseline esperado

Output: arquivo tests/integration/test_drug_dataset.c
```

### Para Testes de Propriedades (Property-Based)
```
Gere testes baseados em propriedades invariantes:
- "Todo SMILES válido deve ter num_atoms > 0"
- "Grafo gerado deve ser conexo (exceto pontos)"
- "Soma de graus dos vértices deve ser 2 * num_edges"

Use geração aleatória de SMILES válidos para fuzzing.
```

---

## Quando Usar

- **Antes de Implementar** (TDD): Escreva testes, depois código
- **Após Bug Fix**: Adicione teste de regressão
- **Code Review**: Verificar cobertura de casos edge

---

## Output Esperado

```c
/**
 * Test: Parse simple linear alkane
 */
void test_parse_linear_alkane() {
    printf("Test: Parse CCCC (butano)... ");
    
    SmilesGraph* g = smiles_parse("CCCC");
    
    // Assert basic structure
    assert(g != NULL);
    assert(g->num_atoms == 4);
    assert(g->num_edges == 3);
    
    // Assert atom types
    for (int i = 0; i < 4; i++) {
        assert(g->atoms[i].type == SMILES_ATOM_C);
    }
    
    // Assert linear connectivity
    for (int i = 0; i < 3; i++) {
        int neighbor = g->col_indices[i];
        assert(neighbor == i + 1);
    }
    
    smiles_graph_free(g);
    printf("OK\n");
}

/**
 * Test: Error handling for NULL input
 */
void test_parse_null_input() {
    printf("Test: NULL input handling... ");
    
    SmilesGraph* g = smiles_parse(NULL);
    assert(g == NULL);
    
    printf("OK\n");
}

/**
 * Test: Error handling for invalid syntax
 */
void test_parse_invalid_syntax() {
    printf("Test: Invalid SMILES syntax... ");
    
    const char* invalid_cases[] = {
        "C(",      // Unmatched parenthesis
        "C1CC",    // Unclosed ring
        "X",       // Invalid atom
        "C==C",    // Double bond symbol
        NULL
    };
    
    for (int i = 0; invalid_cases[i] != NULL; i++) {
        SmilesGraph* g = smiles_parse(invalid_cases[i]);
        assert(g == NULL || g->num_atoms == 0);
        smiles_graph_free(g);
    }
    
    printf("OK\n");
}
```

---

## Integração no CI/CD

```yaml
# .github/workflows/tests.yml
- name: Run Unit Tests
  run: |
    gcc -Wall -Wextra -o test_runner tests/test_main.c
    ./test_runner
    
- name: Check Memory Leaks
  run: |
    valgrind --leak-check=full --error-exitcode=1 ./test_runner
```

---

## Métricas de Cobertura

```bash
# Compilar com cobertura
gcc -fprofile-arcs -ftest-coverage -o test_runner tests/test_main.c

# Executar testes
./test_runner

# Gerar report
gcov test_main.c
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory coverage_html

# Alvo: > 80% de cobertura
```
