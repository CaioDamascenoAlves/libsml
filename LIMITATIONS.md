# Limitações Conhecidas - libsml

> Última atualização: 13 de dezembro de 2025
> Esta página documenta o escopo e as limitações atuais da `libsml`.

---

## Escopo Deliberadamente Restrito

`libsml` não pretende substituir RDKit ou OpenBabel. Seu escopo deliberadamente restrito—**parsing de alta velocidade com foco em cobertura**—permite otimizações agressivas impossíveis em toolkits de propósito geral. A filosofia do projeto é "fazer uma coisa e fazê-la bem": converter SMILES em um grafo molecular o mais rápido possível.

---

## Limitações Atuais

### 1. Validação Química e Semântica

A `libsml` evoluiu de um parser puramente sintático para um que inclui validação semântica, embora com algumas limitações.

| Validação                 | Status          | Notas                                                                 |
|---------------------------|-----------------|-----------------------------------------------------------------------|
| **Sintaxe SMILES**          | **Suportado**     | Valida parênteses, fechamento de anéis e estrutura geral.               |
| **Estereoquímica**          | **Parcialmente Suportado** | Tokens `@`, `@@`, `/`, `\` são parseados, mas a validação completa de geometria complexa está em desenvolvimento. |
| **Valência Química**        | **Suportado (Básica)** | Verificação de valência implementada. Casos hipervalentes complexos ainda em melhoria. |
| **Aromaticidade**           | **Suportado (Básica)**  | Anéis aromáticos são detectados com base na regra de Hückel para sistemas comuns. |
| **Carga e Isótopos**      | **Suportado** | Extrai carga formal (`[NH4+]`), isótopos (`[13C]`) e contagem de hidrogênios. |

**Impacto**: A biblioteca agora oferece um bom equilíbrio entre velocidade e correção química. A validação pode ser ativada por flags para cenários que exigem rigor.

### 2. Algoritmos de Quimioinformática

| Feature                 | Status            | Notas                                                          |
|-------------------------|-------------------|----------------------------------------------------------------|
| **Parsing (Leitura)**     | **Suportado**       | Converte string SMILES para uma estrutura de grafo CSR.        |
| **Canonicalização**       | **Suportado (Básica)** | Algoritmo de Morgan implementado. Garante saída consistente, mas não unicidade absoluta para todos os isômeros. |
| **Percepção de Anéis**    | **Suportado**   | Identifica o Menor Conjunto de Menores Anéis (SSSR). Otimizações para sistemas muito grandes estão no roadmap. |
| **Geração de Fingerprints** | **Não Planejado**   | Fora do escopo do projeto.                                     |
| **Manipulação 3D**      | **Não Planejado**   | Fora do escopo do projeto.                                     |
| **Reações (SMARTS/SMIRKS)** | **Não Suportado**   | Apenas parsing de moléculas individuais é suportado.             |


## Roadmap de Limitações

As prioridades para endereçar estas limitações estão documentadas no [ROADMAP.md](ROADMAP.md). O foco principal está em:
1.  **Aumentar Cobertura**: Melhorar o suporte para casos químicos complexos (estereoquímica, elementos raros) para atingir >95% de cobertura no ChEMBL.
2.  **Validação Científica**: Aumentar a acurácia dos cálculos de propriedades (LogP, TPSA) em comparação com dados experimentais.
3.  **Ecossistema**: Criar bindings para Python para facilitar a integração.

---

> Honestidade sobre limitações fortalece a credibilidade acadêmica e a adoção pragmática.