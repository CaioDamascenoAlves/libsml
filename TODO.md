# TODO - libsml Roadmap

> Última atualização: 8 de dezembro de 2025
> O projeto superou a fase de MVP e agora foca em robustez e paridade de features com toolkits estabelecidos.

---

## PRIORIDADE 1: ROBUSTEZ E VALIDAÇÃO SEMÂNTICA

O parser atual é sintaticamente correto, mas não valida a química da molécula. Esta fase é crítica para garantir que a `libsml` seja confiável em cenários de produção.

- [ ] **Validação de Estereoquímica**
  - [ ] Implementar lógica para interpretar a geometria imposta por marcadores `@`, `@@`, `/`, `\`.
  - [ ] Adicionar testes para validar configurações quirais (regras CIP).
  - [ ] Falhar o parsing para estereoquímica inválida (e.g., átomo não quiral com marcador `@`).

- [ ] **Validação Química (Valência)**
  - [ ] Implementar uma tabela de valências padrão para os elementos.
  - [ ] Verificar a valência de cada átomo após o parsing.
  - [ ] Adicionar suporte para parsing de hidrogênios explícitos `[H]`.

- [ ] **Parsing Avançado de Átomos em Colchetes**
  - [ ] Extrair carga formal (e.g., `[NH4+]`).
  - [ ] Extrair número de massa isotópica (e.g., `[13C]`).
  - [ ] Extrair contagem de hidrogênios explícitos (e.g., `[CH4]`).

- [ ] **Error Reporting Aprimorado**
  - [ ] Fornecer mensagens de erro que indiquem a linha e coluna da falha de parsing.
  - [ ] Criar códigos de erro específicos para diferentes tipos de falha (sintaxe, semântica, valência, etc.).

---

## PRIORIDADE 2: ALGORITMOS FUNDAMENTAIS DE QUIMIOINFORMÁTICA

Para alcançar paridade de features com toolkits como o RDKit, os seguintes algoritmos são essenciais.

- [ ] **Percepção de Anéis (SSSR - Smallest Set of Smallest Rings)**
  - [ ] Implementar um algoritmo de busca de ciclos (e.g., baseado em BFS/DFS).
  - [ ] Validar a contagem de anéis com a fórmula de Euler (`R = E - V + 1`).
  - [ ] Armazenar informações sobre anéis na estrutura `SmilesGraph`.

- [ ] **Percepção de Aromaticidade**
  - [ ] Implementar detecção de anéis aromáticos usando a regra de Hückel (4n+2 elétrons π).
  - [ ] Adicionar uma flag `IS_AROMATIC` para átomos e ligações.
  - [ ] Implementar Kekulização para sistemas aromáticos.

- [ ] **Canonicalização Robusta**
  - [ ] Estender o algoritmo de Morgan para quebrar empates em grafos simétricos.
  - [ ] Garantir que a representação canônica seja única (invariante a isomorfismo).
  - [ ] Incluir informações de estereoquímica na canonicalização.

---

## PRIORIDADE 3: ECOSSISTEMA E INTEGRAÇÃO

Expandir o alcance e a usabilidade da `libsml`.

- [ ] **Bindings para Python**
  - [ ] Criar um wrapper fino usando `ctypes` ou `CFFI`.
  - [ ] Desenvolver uma API Pythonica que se integre com o ecossistema científico (e.g., NumPy).
  - [ ] Publicar o pacote no PyPI.

- [ ] **Documentação Abrangente**
  - [ ] Criar um site de documentação completo usando VitePress (o `make docs-site` já existe).
  - [ ] Escrever tutoriais e guias de uso.
  - [ ] Documentar a API C e Python de forma detalhada.

- [ ] **Benchmarks Contínuos**
  - [ ] Integrar a pipeline de benchmark com um sistema de CI (e.g., GitHub Actions).
  - [ ] Adicionar mais datasets (ChEMBL, ZINC).
  - [ ] Publicar resultados de benchmark em um site ou no `README.md`.

---

## CONCLUÍDO (Principais Marcos)

- [x] **Parser SMILES Funcional**
  - [x] Tokenizer DFA zero-copy.
  - [x] Parser Shunting-yard para ramificações e anéis.
  - [x] Construção de grafo em formato CSR.

- [x] **Alta Performance Alcançada**
  - [x] Throughput de parsing > 1.3M mol/s em hardware moderno.
  - [x] Performance ~21-123x superior ao RDKit.
  - [x] Otimizações implementadas: lookup tables, arena allocation, etc.

- [x] **Canonicalização Básica**
  - [x] Algoritmo de Morgan implementado e funcional.
  - [x] Testes de consistência para a saída canônica.

- [x] **Infraestrutura de Projeto**
  - [x] Makefile para build e testes.
  - [x] Pipeline de benchmark em Python.
  - [x] Estrutura de documentação e tese em LaTeX.