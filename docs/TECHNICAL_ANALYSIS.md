# Análise Técnica: Design e Performance da libsml

> Última atualização: 13 de outubro de 2026 (v0.1.0)
> Todos os números de desempenho vêm de [`benchmarks/CANONICAL_RESULTS.md`](https://github.com/CaioDamascenoAlves/libsml/blob/master/benchmarks/CANONICAL_RESULTS.md).
> Este documento descreve as decisões de arquitetura e design que permitem a alta performance da `libsml`.

---

## Premissa Central

A `libsml` foi projetada com a premissa de que os toolkits de quimioinformática de propósito geral (como RDKit e OpenBabel) carregam um overhead de complexidade e abstração que é desnecessário para a tarefa de parsing puro de SMILES. Ao restringir deliberadamente o escopo e aplicar princípios de design de baixo nível, é possível obter ganhos de performance de uma a quase duas ordens de grandeza: 19–59× em relação ao RDKit e ~22× em relação ao OpenBabel, comparando níveis de trabalho equivalentes (os valores do pipeline completo são provisórios, ver † abaixo).

---

## Arquitetura e Decisões de Design

### 1. Representação CSR (Compressed Sparse Row)

A escolha do formato CSR para representar o grafo molecular é a principal decisão de design.

- **Justificativa**: Grafos moleculares são inerentemente esparsos. O formato CSR oferece complexidade espacial `O(V + E)` e excelente localidade de cache para travessias, em contraste com a complexidade `O(V^2)` e acesso disperso de uma matriz de adjacência.
- **Implementação**: Para contornar o custo de construção do CSR, a `libsml` utiliza um método de duas passadas com `counting sort` dos graus dos átomos. Isso permite a construção direta do CSR em tempo linear `O(V + E)`, evitando a necessidade de estruturas de dados intermediárias ou ordenação `O(E log E)`.

### 2. Header-Only (estilo stb)

A biblioteca é distribuída como um núcleo enxuto (`smiles.h`: tokenizer, parser, grafo CSR, valência, percepção de anéis e aromaticidade) mais três módulos opcionais, também header-only (`smiles_algorithms.h`, `smiles_properties.h`, `smiles_i18n.h`). Para apenas converter SMILES em grafos CSR basta copiar `smiles.h`:
- **Facilidade de Uso**: Elimina a necessidade de um sistema de build complexo; basta incluir o header.
- **Portabilidade**: C99 puro com dependência apenas da `stdlib`, garantindo compatibilidade máxima.

### 3. Data-Oriented Design e Gerenciamento de Memória

- **Bloco único e arena opcional**: os arrays do grafo (átomos, `row_ptr`, `col_indices`, tipos e estereoquímica das ligações) são alocados em um único bloco contíguo e particionados internamente, o que reduz o overhead de alocação e melhora a localidade de cache. Para processamento em lote, `smiles_parse_into` aloca esse bloco em uma `SmilesArena`, liberada de uma vez com `smiles_arena_reset`/`smiles_arena_destroy`. Os dados de percepção de anéis, quando solicitados, são alocados à parte.
- **Zero-Copy Tokenizer**: O tokenizer baseado em DFA (Autômato Finito Determinístico) não cria substrings ou aloca memória para os tokens. Ele apenas retorna ponteiros para o início de cada token na string SMILES original.

---

## Análise de Performance

Os benchmarks foram executados em um AMD Ryzen 5 5500U (6 núcleos / 12 threads, AVX2), Linux 6.12, GCC com `-O3 -march=native -DNDEBUG -flto` (`-fopenmp` para multi-thread), mediana de 3 execuções.

**Dataset**: ChEMBL 36 (2.854.815 moléculas, 100% analisadas com sucesso).

| Nível de validação (flags) | 1 thread (mol/s) | 12 threads (mol/s) |
|----------------------------|------------------|--------------------|
| Sintático (`0x00`) | 832.000 | **5.042.000** |
| + Valência (`0x01`, padrão de `smiles_parse`) | 634.000 | 3.770.000 |
| + Percepção de anéis (`0x03`) † | 437.000 | 2.802.000 |
| Completo: + aromaticidade (`0x07`) † | 417.000 | 2.702.000 |

† Provisório: medido com a percepção de anéis anterior, que não calculava uma SSSR verdadeira. Será medido novamente após a correção da percepção de anéis.

No nível sintático, a base ChEMBL inteira é convertida em grafos CSR em ~3,4 s em uma thread e em ~0,57 s em 12 threads.

### Análise dos Resultados
1.  **Custo dominante**: a percepção de anéis é a etapa mais cara (medida com a implementação anterior, ela reduzia o throughput aproximadamente à metade em relação ao nível de valência). Por isso `smiles_parse` valida apenas valência, e anéis/aromaticidade são opcionais via `smiles_parse_ex(str, SMILES_PARSE_FULL_VALIDATION)`.
2.  **Escalabilidade**: o speedup é quase linear até 4 threads (3,61×, eficiência de 90%) e atinge 6,10× em 12 threads (eficiência de 51%, com SMT além dos 6 núcleos físicos).
3.  **Localidade de memória**: em 100.000 moléculas do ChEMBL, a `libsml` apresenta taxa de cache miss de 4,32% contra 20,41% do RDKit e IPC de 1,90 contra 1,58; cada molécula mantida em memória ocupa ~1,87 KB, contra ~23,3 KB no RDKit e ~14,1 KB no OpenBabel.

---

## Trade-offs e Limitações

A alta performance da `libsml` é um resultado direto de seu escopo restrito.

- **Validação Química Graduada**: o nível padrão valida valência de forma deliberadamente permissiva (aceita algumas estruturas que o RDKit rejeita na sanitização); percepção de anéis e aromaticidade são opcionais. O modelo de aromaticidade ainda confia na aromaticidade escrita na entrada (por exemplo, `c1ccc1` permanece aromático).
- **Canonicalização Básica**: O algoritmo de Morgan implementado garante uma saída consistente para uma dada entrada, mas não garante unicidade absoluta para todos os casos de isômeros complexos, ao contrário de implementações mais completas como a do RDKit.
- **Funcionalidades Limitadas**: além de descritores simples no módulo opcional `smiles_properties.h` (LogP, TPSA, massa molecular, Lipinski), o projeto não inclui (e não planeja incluir) geração de fingerprints ou manipulação 3D.

**Conclusão**: A `libsml` não é um substituto do RDKit, mas sim uma ferramenta complementar e especializada para pipelines de processamento em lote que exigem a conversão mais rápida possível de grandes datasets de SMILES para uma representação de grafo.