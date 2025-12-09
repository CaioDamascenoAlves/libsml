# MISSION: Internacionalização e Acessibilidade - libsml

> **Data de Criação**: 8 de dezembro de 2025  
> **Objetivo**: Implementar i18n e a11y no projeto libsml para maximizar competitividade em editais de fomento e democratizar acesso à quimioinformática.

---

## 🎯 CONTEXTO ESTRATÉGICO

O projeto libsml precisa se posicionar como uma ferramenta de **democratização científica** para competir em editais nacionais (FAPEMIG, CNPq, Serrapilheira) e internacionais (CZI, NumFOCUS). 

**Diferencial competitivo**: Enquanto RDKit e OpenBabel são ferramentas técnicas para especialistas, a libsml será acessível a:
- Cientistas não-anglófonos (Brasil, América Latina, África lusófona)
- Estudantes de ensino médio/graduação (educação)
- Pesquisadores com deficiência visual (acessibilidade)

---

## 📋 MISSÃO: IMPLEMENTAÇÃO COMPLETA

### **FASE 1: Refatorar Error Handling (Enum-based)**

#### 1.1. Criar arquivo `include/smiles_errors.h`

```c
#ifndef SMILES_ERRORS_H
#define SMILES_ERRORS_H

/**
 * @brief Error codes for SMILES parsing operations
 * @note These codes are stable API - never change values
 */
typedef enum {
    SMILES_SUCCESS = 0,
    
    /* Lexical errors (100-199) */
    SMILES_ERR_INVALID_CHARACTER = 100,
    SMILES_ERR_UNEXPECTED_EOF = 101,
    SMILES_ERR_INVALID_BRACKET_ATOM = 102,
    
    /* Syntactic errors (200-299) */
    SMILES_ERR_UNBALANCED_PARENTHESES = 200,
    SMILES_ERR_UNCLOSED_RING = 201,
    SMILES_ERR_DUPLICATE_RING_NUMBER = 202,
    SMILES_ERR_INVALID_BOND_SYNTAX = 203,
    
    /* Semantic/Chemical errors (300-399) */
    SMILES_ERR_VALENCE_EXCEEDED = 300,
    SMILES_ERR_INVALID_STEREOCHEMISTRY = 301,
    SMILES_ERR_INVALID_AROMATICITY = 302,
    
    /* Memory/Resource errors (400-499) */
    SMILES_ERR_OUT_OF_MEMORY = 400,
    SMILES_ERR_STACK_OVERFLOW = 401
} SmilesError;

/**
 * @brief Get human-readable error message
 * @param error The error code
 * @param lang Language code ("en", "pt-BR", "es")
 * @return Localized error message (static string, do not free)
 */
const char* smiles_strerror(SmilesError error, const char* lang);

/**
 * @brief Get detailed error context (line, column, snippet)
 * @param error The error code
 * @param input Original SMILES string
 * @param position Error position in string
 * @param buffer Output buffer for formatted message
 * @param buffer_size Size of output buffer
 */
void smiles_format_error(SmilesError error, const char* input, 
                         size_t position, char* buffer, size_t buffer_size);

#endif /* SMILES_ERRORS_H */
```

#### 1.2. Implementar `src/smiles_errors.c`

```c
#include "smiles_errors.h"
#include <string.h>
#include <stdio.h>

/* English messages (default) */
static const char* ERROR_MESSAGES_EN[] = {
    [SMILES_SUCCESS] = "Success",
    [SMILES_ERR_INVALID_CHARACTER] = "Invalid character in SMILES string",
    [SMILES_ERR_UNEXPECTED_EOF] = "Unexpected end of SMILES string",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Malformed bracketed atom specification",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Unbalanced parentheses in branch",
    [SMILES_ERR_UNCLOSED_RING] = "Ring closure marker without matching pair",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Ring number used more than twice",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Invalid bond specification",
    [SMILES_ERR_VALENCE_EXCEEDED] = "Atom exceeds maximum valence",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Invalid stereochemistry annotation",
    [SMILES_ERR_INVALID_AROMATICITY] = "Invalid aromatic ring structure",
    [SMILES_ERR_OUT_OF_MEMORY] = "Memory allocation failed",
    [SMILES_ERR_STACK_OVERFLOW] = "Parser stack overflow"
};

/* Portuguese (Brazil) messages */
static const char* ERROR_MESSAGES_PT_BR[] = {
    [SMILES_SUCCESS] = "Sucesso",
    [SMILES_ERR_INVALID_CHARACTER] = "Caractere inválido na string SMILES",
    [SMILES_ERR_UNEXPECTED_EOF] = "Fim inesperado da string SMILES",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Especificação de átomo entre colchetes malformada",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Parênteses desbalanceados na ramificação",
    [SMILES_ERR_UNCLOSED_RING] = "Marcador de fechamento de anel sem par correspondente",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Número de anel usado mais de duas vezes",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Especificação de ligação inválida",
    [SMILES_ERR_VALENCE_EXCEEDED] = "Átomo excede valência máxima permitida",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Anotação de estereoquímica inválida",
    [SMILES_ERR_INVALID_AROMATICITY] = "Estrutura de anel aromático inválida",
    [SMILES_ERR_OUT_OF_MEMORY] = "Falha na alocação de memória",
    [SMILES_ERR_STACK_OVERFLOW] = "Stack overflow do parser"
};

/* Spanish messages */
static const char* ERROR_MESSAGES_ES[] = {
    [SMILES_SUCCESS] = "Éxito",
    [SMILES_ERR_INVALID_CHARACTER] = "Carácter inválido en la cadena SMILES",
    [SMILES_ERR_UNEXPECTED_EOF] = "Fin inesperado de la cadena SMILES",
    [SMILES_ERR_INVALID_BRACKET_ATOM] = "Especificación de átomo entre corchetes malformada",
    [SMILES_ERR_UNBALANCED_PARENTHESES] = "Paréntesis desbalanceados en la ramificación",
    [SMILES_ERR_UNCLOSED_RING] = "Marcador de cierre de anillo sin par correspondiente",
    [SMILES_ERR_DUPLICATE_RING_NUMBER] = "Número de anillo usado más de dos veces",
    [SMILES_ERR_INVALID_BOND_SYNTAX] = "Especificación de enlace inválida",
    [SMILES_ERR_VALENCE_EXCEEDED] = "El átomo excede la valencia máxima",
    [SMILES_ERR_INVALID_STEREOCHEMISTRY] = "Anotación de estereoquímica inválida",
    [SMILES_ERR_INVALID_AROMATICITY] = "Estructura de anillo aromático inválida",
    [SMILES_ERR_OUT_OF_MEMORY] = "Fallo en la asignación de memoria",
    [SMILES_ERR_STACK_OVERFLOW] = "Desbordamiento de pila del parser"
};

const char* smiles_strerror(SmilesError error, const char* lang) {
    if (error < 0 || error >= 500) {
        return "Unknown error";
    }
    
    if (lang && strcmp(lang, "pt-BR") == 0) {
        return ERROR_MESSAGES_PT_BR[error];
    } else if (lang && strcmp(lang, "es") == 0) {
        return ERROR_MESSAGES_ES[error];
    }
    
    return ERROR_MESSAGES_EN[error]; /* Default to English */
}

void smiles_format_error(SmilesError error, const char* input, 
                         size_t position, char* buffer, size_t buffer_size) {
    const char* msg = smiles_strerror(error, NULL);
    
    /* Calculate line and column */
    size_t line = 1, column = 1;
    for (size_t i = 0; i < position && input[i]; i++) {
        if (input[i] == '\n') {
            line++;
            column = 1;
        } else {
            column++;
        }
    }
    
    /* Format message with context */
    snprintf(buffer, buffer_size, 
             "%s at position %zu (line %zu, column %zu)\n"
             "  Near: ...%.*s...",
             msg, position, line, column,
             (int)(position < 10 ? position : 10),
             input + (position > 10 ? position - 10 : 0));
}
```

#### 1.3. Atualizar `include/smiles.h` para usar `SmilesError`

**REGRA CRÍTICA**: Todas as funções que podem falhar devem retornar `SmilesError` ou aceitar um ponteiro `SmilesError* out_error`.

```c
/* OLD API (deprecated) */
SmilesGraph* smiles_parse(const char* smiles_string);

/* NEW API (with error reporting) */
SmilesGraph* smiles_parse_ex(const char* smiles_string, SmilesError* out_error);
```

---

### **FASE 2: Módulo de Descrição Semântica (Acessibilidade)**

#### 2.1. Criar `include/smiles_describe.h`

```c
#ifndef SMILES_DESCRIBE_H
#define SMILES_DESCRIBE_H

#include "smiles.h"

/**
 * @brief Generate human-readable description of molecular structure
 * @note Designed for screen readers and educational purposes
 * 
 * @param graph Parsed molecular graph
 * @param lang Language code ("en", "pt-BR", "es")
 * @param buffer Output buffer
 * @param buffer_size Size of output buffer
 * @return Number of characters written (excluding null terminator)
 * 
 * @example
 *   For "CCO" (ethanol):
 *   en: "Linear chain of 3 atoms: 2 carbons and 1 oxygen"
 *   pt-BR: "Cadeia linear de 3 átomos: 2 carbonos e 1 oxigênio"
 */
size_t smiles_describe_structure(const SmilesGraph* graph, const char* lang,
                                  char* buffer, size_t buffer_size);

/**
 * @brief Generate detailed chemical description
 * @note Includes ring information, stereochemistry, etc.
 */
size_t smiles_describe_detailed(const SmilesGraph* graph, const char* lang,
                                 char* buffer, size_t buffer_size);

#endif /* SMILES_DESCRIBE_H */
```

#### 2.2. Implementar descritor básico em `src/smiles_describe.c`

```c
#include "smiles_describe.h"
#include <stdio.h>
#include <string.h>

static void count_atoms_by_type(const SmilesGraph* graph, 
                                 int counts[SMILES_ATOM_UNKNOWN + 1]) {
    memset(counts, 0, sizeof(int) * (SMILES_ATOM_UNKNOWN + 1));
    for (int i = 0; i < graph->num_atoms; i++) {
        counts[graph->atoms[i].type]++;
    }
}

size_t smiles_describe_structure(const SmilesGraph* graph, const char* lang,
                                  char* buffer, size_t buffer_size) {
    if (!graph || !buffer || buffer_size == 0) return 0;
    
    int counts[SMILES_ATOM_UNKNOWN + 1];
    count_atoms_by_type(graph, counts);
    
    size_t written = 0;
    
    if (lang && strcmp(lang, "pt-BR") == 0) {
        written = snprintf(buffer, buffer_size,
            "Molécula com %d átomo%s: ",
            graph->num_atoms, graph->num_atoms > 1 ? "s" : "");
        
        /* List atom counts */
        if (counts[SMILES_ATOM_C] > 0) {
            written += snprintf(buffer + written, buffer_size - written,
                "%d carbono%s", counts[SMILES_ATOM_C],
                counts[SMILES_ATOM_C] > 1 ? "s" : "");
        }
        if (counts[SMILES_ATOM_O] > 0) {
            written += snprintf(buffer + written, buffer_size - written,
                ", %d oxigênio%s", counts[SMILES_ATOM_O],
                counts[SMILES_ATOM_O] > 1 ? "s" : "");
        }
        /* ... outros elementos ... */
        
    } else {
        /* English (default) */
        written = snprintf(buffer, buffer_size,
            "Molecule with %d atom%s: ",
            graph->num_atoms, graph->num_atoms > 1 ? "s" : "");
        
        if (counts[SMILES_ATOM_C] > 0) {
            written += snprintf(buffer + written, buffer_size - written,
                "%d carbon%s", counts[SMILES_ATOM_C],
                counts[SMILES_ATOM_C] > 1 ? "s" : "");
        }
        /* ... */
    }
    
    return written;
}
```

---

### **FASE 3: Documentação Multi-idioma (VitePress)**

#### 3.1. Configurar i18n no VitePress

Criar `docs/.vitepress/config.ts`:

```typescript
import { defineConfig } from 'vitepress'

export default defineConfig({
  title: 'libsml',
  description: 'High-performance SMILES parser in pure C',
  
  locales: {
    root: {
      label: 'English',
      lang: 'en-US',
      themeConfig: {
        nav: [
          { text: 'Guide', link: '/guide/' },
          { text: 'API', link: '/api/' },
          { text: 'Benchmarks', link: '/benchmarks/' }
        ]
      }
    },
    'pt-BR': {
      label: 'Português (Brasil)',
      lang: 'pt-BR',
      themeConfig: {
        nav: [
          { text: 'Guia', link: '/pt-BR/guide/' },
          { text: 'API', link: '/pt-BR/api/' },
          { text: 'Benchmarks', link: '/pt-BR/benchmarks/' }
        ]
      }
    },
    'es': {
      label: 'Español',
      lang: 'es',
      themeConfig: {
        nav: [
          { text: 'Guía', link: '/es/guide/' },
          { text: 'API', link: '/es/api/' },
          { text: 'Benchmarks', link: '/es/benchmarks/' }
        ]
      }
    }
  }
})
```

#### 3.2. Estrutura de diretórios

```
docs/
├── index.md (English)
├── guide/
│   ├── getting-started.md
│   └── accessibility.md (NEW!)
├── pt-BR/
│   ├── index.md
│   └── guide/
│       ├── introducao.md
│       └── acessibilidade.md
└── es/
    ├── index.md
    └── guide/
        ├── introduccion.md
        └── accesibilidad.md
```

#### 3.3. Criar página de Acessibilidade

`docs/guide/accessibility.md`:

```markdown
# Accessibility Features

libsml is designed to be accessible to researchers with visual impairments through semantic structure descriptions.

## Screen Reader Support

Instead of hearing "c one c c c c c one" for benzene (`c1ccccc1`), libsml generates:

**"Aromatic ring with 6 carbon atoms"**

### Usage Example

\`\`\`c
#include "smiles_describe.h"

SmilesGraph* graph = smiles_parse("c1ccccc1");
char description[256];

smiles_describe_structure(graph, "en", description, sizeof(description));
printf("%s\n", description);  // "Aromatic ring with 6 carbon atoms"
\`\`\`

## Educational Mode

For teaching chemistry to beginners, enable detailed descriptions:

\`\`\`c
smiles_describe_detailed(graph, "en", description, sizeof(description));
// Output: "Benzene: planar hexagonal aromatic ring with alternating double bonds"
\`\`\`

## Multilingual Support

Available in:
- English (`"en"`)
- Português Brasileiro (`"pt-BR"`)
- Español (`"es"`)
```

---

### **FASE 4: Testes e Validação**

#### 4.1. Adicionar testes em `tests/test_i18n.c`

```c
#include "../include/smiles_errors.h"
#include "../include/smiles_describe.h"
#include <assert.h>
#include <string.h>

void test_error_messages_multilingual() {
    /* Test English */
    const char* msg_en = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "en");
    assert(strstr(msg_en, "valence") != NULL);
    
    /* Test Portuguese */
    const char* msg_pt = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "pt-BR");
    assert(strstr(msg_pt, "valência") != NULL);
    
    /* Test Spanish */
    const char* msg_es = smiles_strerror(SMILES_ERR_VALENCE_EXCEEDED, "es");
    assert(strstr(msg_es, "valencia") != NULL);
}

void test_description_multilingual() {
    SmilesGraph* graph = smiles_parse("CCO");
    char buffer[256];
    
    /* English */
    smiles_describe_structure(graph, "en", buffer, sizeof(buffer));
    assert(strstr(buffer, "carbon") != NULL);
    
    /* Portuguese */
    smiles_describe_structure(graph, "pt-BR", buffer, sizeof(buffer));
    assert(strstr(buffer, "carbono") != NULL);
    
    smiles_graph_free(graph);
}

int main() {
    test_error_messages_multilingual();
    test_description_multilingual();
    printf("All i18n tests passed!\n");
    return 0;
}
```

---

## 🎯 CRITÉRIOS DE SUCESSO

A missão estará completa quando:

- [ ] **API sem strings hardcoded**: Todas as mensagens via `smiles_strerror()`
- [ ] **3 idiomas suportados**: en, pt-BR, es
- [ ] **Descritor semântico funcional**: `smiles_describe_structure()` implementado
- [ ] **Documentação trilíngue**: VitePress configurado com 3 locales
- [ ] **Testes passando**: `make test` inclui testes i18n
- [ ] **README atualizado**: Mencionar features de acessibilidade

---

## 📊 IMPACTO ESPERADO

### Para Editais de Fomento

**FAPEMIG/CNPq**: "Projeto promove inclusão digital e acessibilidade em ferramentas científicas"

**Serrapilheira**: "Democratização do acesso à quimioinformática em países em desenvolvimento"

**CZI EOSS**: "First-class accessibility support for visually impaired researchers"

### Para Adoção

- **Educação**: Professores podem usar em aulas de química (descrições em português)
- **PcD**: Pesquisadores com deficiência visual podem entender estruturas
- **Global South**: Cientistas lusófonos/hispanófonos não dependem de inglês técnico

---

## 🚀 EXECUÇÃO IMEDIATA

**Comando para o agente CLI:**

```bash
# 1. Criar arquivos base
touch include/smiles_errors.h src/smiles_errors.c
touch include/smiles_describe.h src/smiles_describe.c
touch tests/test_i18n.c

# 2. Implementar conforme especificação acima

# 3. Atualizar Makefile
# Adicionar smiles_errors.o e smiles_describe.o ao build

# 4. Testar
make clean && make test

# 5. Commit
git add .
git commit -m "feat(i18n): Add multilingual error messages and semantic descriptions

- Implement enum-based error handling (smiles_errors.h)
- Add semantic structure descriptions for screen readers
- Support en, pt-BR, and es locales
- Enable accessibility features for visually impaired researchers

Refs: MISSION_I18N_A11Y.md
Funding target: FAPEMIG, CNPq, CZI EOSS"
```

---

## 📝 PROMPT PARA AGENTE CLI

Copie e cole este prompt no seu agente (aider, cursor, etc.):

```
You are implementing internationalization (i18n) and accessibility (a11y) features 
for the libsml project, a high-performance SMILES parser in C.

MISSION: Execute PHASE 1-4 from MISSION_I18N_A11Y.md

CONSTRAINTS:
1. Maintain zero external dependencies (pure C99 + stdlib)
2. No runtime overhead when i18n features are not used
3. All strings must be compile-time constants (no gettext)
4. Error codes are stable API - NEVER change enum values

IMPLEMENTATION ORDER:
1. Create smiles_errors.h with SmilesError enum
2. Implement smiles_errors.c with trilingual messages (en, pt-BR, es)
3. Create smiles_describe.h for semantic descriptions
4. Implement basic structure describer in smiles_describe.c
5. Add tests in tests/test_i18n.c
6. Update Makefile to include new object files
7. Update README.md with accessibility features

VALIDATION:
- Run `make test` - all tests must pass
- Run `make memcheck` - zero memory leaks
- Manually test: compile example with different locales

COMMIT MESSAGE FORMAT:
feat(i18n): Add multilingual support and accessibility features

Implements error messages in en/pt-BR/es and semantic descriptions
for screen readers. Targets FAPEMIG/CNPq/CZI funding requirements.

Start with PHASE 1. Ask for confirmation before proceeding to next phase.
```

---

**Está pronto para executar?** Posso gerar os arquivos completos se preferir começar já com o código pronto! 🚀
