# Limitações Conhecidas - libsml

> Última atualização: 8 de dezembro de 2025
> Esta página documenta o escopo e as limitações atuais da `libsml`.

---

## Escopo Deliberadamente Restrito

`libsml` não pretende substituir RDKit ou OpenBabel. Seu escopo deliberadamente restrito—**parsing puro sem validação química completa**—permite otimizações agressivas impossíveis em toolkits de propósito geral. A filosofia do projeto é "fazer uma coisa e fazê-la bem": converter SMILES em um grafo molecular o mais rápido possível.

---

## Limitações Atuais

### 1. Validação Química e Semântica

A principal limitação da `libsml` é que ela é um parser **sintático**, não **semântico**. Isso significa que ela valida se a string SMILES está bem formada, mas não se a molécula que ela representa é quimicamente válida.

| Validação                 | Status          | Notas                                                                 |
|---------------------------|-----------------|-----------------------------------------------------------------------|
| **Sintaxe SMILES**          | **Suportado**     | Valida parênteses, fechamento de anéis e estrutura geral.               |
| **Estereoquímica**          | **Ignorada**      | Tokens `@`, `@@`, `/`, `\` são parseados, mas a geometria não é validada. |
| **Valência Química**        | **Não Suportado** | Não há verificação de valência. `C(C)(C)(C)(C)C` (carbono com 6 vizinhos) será parseado sem erro. |
| **Aromaticidade**           | **Não Validada**  | Átomos aromáticos (minúsculos) são aceitos, mas a regra de Hückel não é verificada. |
| **Carga e Isótopos**      | **Não Suportado** | Informações em colchetes como `[NH4+]` ou `[13C]` não são extraídas.   |

**Impacto**: A velocidade da `libsml` vem do fato de pular essas validações. Para aplicações que exigem rigor químico, recomenda-se usar a `libsml` para um parsing rápido inicial e, em seguida, validar as moléculas resultantes com uma ferramenta como o RDKit.

### 2. Algoritmos de Quimioinformática

| Feature                 | Status            | Notas                                                          |
|-------------------------|-------------------|----------------------------------------------------------------|
| **Parsing (Leitura)**     | **Suportado**       | Converte string SMILES para uma estrutura de grafo CSR.        |
| **Canonicalização**       | **Suportado (Básica)** | Algoritmo de Morgan implementado. Garante saída consistente, mas não unicidade absoluta para todos os isômeros. |
| **Percepção de Anéis**    | **Não Suportado**   | A biblioteca não oferece uma API para identificar ou contar anéis (SSSR). |
| **Geração de Fingerprints** | **Não Planejado**   | Fora do escopo do projeto.                                     |
| **Manipulação 3D**      | **Não Planejado**   | Fora do escopo do projeto.                                     |
| **Reações (SMARTS/SMIRKS)** | **Não Suportado**   | Apenas parsing de moléculas individuais é suportado.             |


## Roadmap de Limitações

As prioridades para endereçar estas limitações estão documentadas no [TODO.md](TODO.md). O foco principal está em:
1.  **Validação Semântica**: Adicionar verificação de valência e estereoquímica.
2.  **Algoritmos Fundamentais**: Implementar percepção de anéis e aromaticidade.
3.  **Ecossistema**: Criar bindings para Python para facilitar a integração.

---

> Honestidade sobre limitações fortalece a credibilidade acadêmica e a adoção pragmática.