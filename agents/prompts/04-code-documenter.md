# Prompt 4: Documentador de Código

## Contexto
Use este prompt para manter sincronização entre código C e documentação técnica.

---

## Prompt Completo

```
Acabei de implementar a seguinte função em C para o projeto libsml:

[COLE O CÓDIGO AQUI]

TAREFAS:

1. COMENTÁRIOS DOXYGEN:
   Adicione comentários Doxygen completos incluindo:
   - @brief (descrição concisa)
   - @param (cada parâmetro com significado)
   - @return (valor de retorno e condições de erro)
   - @note (ownership, side effects, thread-safety)
   - @complexity (Big O notação)
   - @example (snippet de uso)

2. ATUALIZAR DOCUMENTAÇÃO:
   Modifique `docs/api/parser.md` para incluir:
   - Descrição da função em alto nível
   - Casos de uso típicos
   - Possíveis erros e como tratá-los

3. ATUALIZAR DIAGRAMA:
   Se essa função modifica o fluxo de dados principal, atualize o diagrama Mermaid em `docs/architecture/system-design.md`.

DIRETRIZES:
- Comentários devem ser claros para alguém que não conhece SMILES
- Mencione invariantes e pré-condições
- Se houver possibilidade de undefined behavior, documente explicitamente
```

---

## Quando Usar

**Sempre que**:
- Adicionar função pública ao header
- Modificar assinatura de função existente
- Implementar algoritmo complexo

---

## Exemplo de Uso

```bash
# Após escrever nova função
cat src/parser.c | grep -A 30 "smiles_parse_ring"

# Invocar agente
aider --message "Documente a função smiles_parse_ring seguindo o prompt 04-code-documenter"
```

---

## Output Esperado

### 1. Código com Doxygen
```c
/**
 * @brief Parse ring closure notation in SMILES string
 * 
 * Handles both single-digit (1-9) and double-digit (%10-%99) ring
 * closure markers. Updates graph structure to add edges between
 * ring opening and closing atoms.
 * 
 * @param[in] parser Current parser state
 * @param[in] ring_id Ring identifier (1-99)
 * @param[out] error Error code if parsing fails
 * @return true if ring parsed successfully, false otherwise
 * 
 * @note This function modifies parser->graph in-place
 * @note Ring IDs must be unique within scope
 * @complexity O(1) average, O(n) worst case for ring lookup
 * 
 * @example
 * // Parse benzene: c1ccccc1
 * SmilesGraph* g = smiles_parse("c1ccccc1");
 * assert(g->num_atoms == 6);
 */
bool smiles_parse_ring(ParserState* parser, int ring_id, SmilesError* error);
```

### 2. Markdown Atualizado
```markdown
## smiles_parse_ring()

Processa notação de fechamento de anéis em strings SMILES.

### Sintaxe SMILES
- Dígito simples: `c1ccccc1` (benzeno)
- Dígito duplo: `C%10CCCCCCCCCC%10` (anel de 10 carbonos)

### Implementação
Usa hash table interna para mapear ring IDs a índices de átomos...
```

---

## Validação

```bash
# Gerar documentação Doxygen
doxygen Doxyfile

# Verificar se HTML foi gerado
open docs/doxygen/html/index.html

# Validar Markdown
markdownlint docs/api/*.md
```
