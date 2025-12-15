# Próximos Passos para o Projeto libsml

> Última atualização: 8 de dezembro de 2025
> Este documento descreve o roadmap de desenvolvimento após a conclusão do MVP (Minimum Viable Product) e a validação da performance.

Com base na análise completa do estado atual do projeto, os próximos passos devem se concentrar em transformar a `libsml` de um parser extremamente rápido, porém sintático, em uma ferramenta de quimioinformática mais robusta e útil, sem sacrificar sua filosofia minimalista.

As prioridades podem ser divididas em três grandes áreas:

---

## Prioridade 1: Robustez e Validação Semântica

O parser atual é funcional e performático, mas confia cegamente na validade química da string SMILES de entrada. Para que a biblioteca seja confiável em pipelines de produção, é crucial implementar uma camada de validação semântica.

-   **Implementar Validação de Estereoquímica**: Atualmente, os marcadores `@`, `@@`, `/`, e `\` são ignorados. O próximo passo é interpretar essa informação para validar a geometria da molécula, rejeitando estruturas com quiralidade inválida.
-   **Implementar Validação de Valência**: Adicionar uma tabela de valências para os elementos mais comuns e verificar se algum átomo excede sua capacidade de ligação. Isso evitaria que moléculas quimicamente impossíveis, como um carbono com seis vizinhos, fossem parseadas com sucesso.
-   **Aprimorar o Parsing de Átomos em Colchetes**: Estender o parser para extrair informações importantes como carga formal (`[NH4+]`), isótopos (`[13C]`) e contagem explícita de hidrogênios.
-   **Melhorar o Relatório de Erros**: Em vez de simplesmente falhar, o parser deve retornar mensagens de erro mais informativas, indicando o tipo de erro (sintaxe, valência, etc.) e a posição na string, o que facilitaria muito a depuração para o usuário final.

---

## Prioridade 2: Algoritmos Fundamentais de Quimioinformática

Para aumentar a utilidade da `libsml` e aproximá-la da paridade de features com outros toolkits, a implementação de algoritmos de análise de grafos é essencial.

-   **Implementar Percepção de Anéis (SSSR)**: Desenvolver uma função que identifique o "Menor Conjunto de Menores Anéis" (SSSR). Esta é uma funcionalidade básica para muitos algoritmos de quimioinformática e análises de descritores moleculares.
-   **Implementar Percepção de Aromaticidade**: Adicionar a capacidade de detectar anéis aromáticos com base na regra de Hückel. Isso permitiria que a biblioteca validasse a aromaticidade em vez de apenas confiar nos caracteres minúsculos da string SMILES.
-   **Melhorar a Canonicalização**: O algoritmo de Morgan atual é rápido, mas não garante unicidade para estruturas complexas. O próximo passo seria estendê-lo para quebrar empates em grafos simétricos, tornando a saída canônica verdadeiramente única e confiável para uso em bancos de dados.

---

## Prioridade 3: Ecossistema e Integração

Para que a `libsml` seja adotada pela comunidade, ela precisa ser facilmente acessível a partir das linguagens mais usadas em ciência de dados e quimioinformática.

-   **Criar Bindings para Python**: Esta é a etapa de maior impacto para a adoção. Um wrapper em Python, usando `ctypes` ou `CFFI`, que exponha a funcionalidade de parsing de alta performance para o ecossistema Python (integrando-se com NumPy, por exemplo) tornaria a `libsml` uma alternativa viável ao RDKit para tarefas de pré-processamento em larga escala.
-   **Desenvolver a Documentação Pública**: Utilizar a estrutura VitePress já existente para criar um site de documentação completo, com tutoriais, guias de API e explicações sobre as decisões de design.
-   **Estabelecer Benchmarks Contínuos**: Integrar a pipeline de benchmark recém-criada a um sistema de Integração Contínua (CI) como o GitHub Actions. Isso garantiria que a performance não regredisse com novas features e forneceria uma fonte pública e transparente sobre a performance da biblioteca.

---

Ao seguir estes passos, a `libsml` pode evoluir de uma prova de conceito de alta performance para uma ferramenta indispensável no arsenal do quimioinformata computacional.
