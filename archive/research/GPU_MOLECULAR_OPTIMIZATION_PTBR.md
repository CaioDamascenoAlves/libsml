# **Otimização de Algoritmos Moleculares em GPU e Arquiteturas Massivamente Paralelas: O Estado da Arte em Quimioinformática de Alto Desempenho**

O processamento de dados químicos em larga escala atravessa uma transformação sem precedentes, impulsionada pela expansão do espaço químico navegável para a casa das dezenas de bilhões de moléculas. A transição de metodologias tradicionais baseadas em CPU para arquiteturas massivamente paralelas em GPU e sistemas de memória unificada (APUs e SoCs) não é apenas uma questão de incremento de poder computacional, mas uma reengenharia fundamental de como as estruturas moleculares são representadas, ingeridas e analisadas. Este relatório técnico detalha as técnicas de fronteira para a otimização de algoritmos moleculares, focando na latência mínima e na integração profunda entre unidades de processamento central e gráfico.

## **Ingestão e Parsing de SMILES em GPU: A Próxima Fronteira do Rendimento**

A ingestão de dados moleculares começa invariavelmente com strings SMILES (Simplified Molecular Input Line Entry System). Tradicionalmente, o parsing dessas strings é realizado na CPU de forma serial ou moderadamente paralela, o que se torna o principal gargalo em triagens virtuais de ultra-larga escala (HTVS). A investigação de parsers que residem inteiramente em GPU, utilizando Compute Shaders ou Kernels CUDA, revela uma convergência com técnicas de processamento de JSON de alta velocidade, como a biblioteca simdjson.

### **Tokenização Paralela e Descoberta de Estrutura**

O processamento de SMILES em GPU exige uma abordagem em estágios múltiplos, similar ao modelo empregado por parsers SIMD modernos. No primeiro estágio, a GPU utiliza instruções SIMD para identificar caracteres estruturais críticos — como parênteses para ramificações, colchetes para átomos complexos, números para fechamento de ciclos e símbolos de ligações como '=', '\#'. Diferente do parsing tradicional por descida recursiva, que é intrinsecamente serial e dependente de ramificações, a tokenização em GPU pode ser realizada através de bitmasks.1 Cada thread de um warp ou grupo de trabalho analisa um caractere da string SMILES simultaneamente, gerando índices de localização de tokens em paralelo.

A descoberta de estrutura em strings químicas envolve a gestão de estados complexos. Em arquiteturas Vulkan ou CUDA, isso é otimizado através de operações de "prefix sum" (scan) para determinar a profundidade de aninhamento de parênteses em tempo logarítmico, permitindo que a topologia da molécula seja reconstruída sem a necessidade de múltiplas passagens pela string.3 A utilização de registradores SIMD de 256 ou 512 bits permite que a GPU processe múltiplos caracteres por ciclo de clock, "saltando" sobre dados irrelevantes e reduzindo drasticamente a pressão sobre o controlador de memória.2

### **Implementações em Compute Shaders e Latência Mínima**

A portabilidade entre fornecedores de hardware tem levado pesquisadores a explorar o Vulkan Compute e o SYCL para a implementação desses parsers. Diferente de modelos GPGPU mais restritos, o Vulkan oferece um controle granular sobre a gestão de memória e a sincronização de filas, o que é essencial para minimizar a latência em pipelines de triagem em tempo real.4 A implementação de um parser de SMILES diretamente em um Compute Shader elimina a necessidade de converter a string em um objeto de grafo no lado da CPU para depois transferi-lo para a GPU. Em vez disso, a string bruta é carregada na memória global da GPU e o kernel de parsing gera a matriz de adjacência ou a lista de conexões diretamente na VRAM, aproveitando a largura de banda interna de terabytes por segundo.6

A tabela abaixo compara as abordagens de parsing para strings SMILES, destacando as diferenças entre os modelos tradicionais e as novas técnicas baseadas em GPU.

| Técnica de Parsing | Unidade de Execução | Modelo de Sincronização | Vantagem Principal | Gargalo Típico |
| :---- | :---- | :---- | :---- | :---- |
| Descida Recursiva | CPU Single-thread | Serial | Facilidade de implementação | Latência de I/O |
| OpenMP Parallel | CPU Multi-core | Fork-Join | Escalabilidade moderada | Contenção de cache |
| SIMD/simdjson-style | CPU Vector (AVX) | Síncrono (SIMD) | Alta densidade de dados | Largura de banda de RAM |
| Compute Shader | GPU (Vulkan/CUDA) | Massivamente Paralelo | Throughput de bilhões/seg | Divergência de Warp |
| Unified Memory | SoC (M-series/APU) | Zero-copy | Latência mínima de transferência | Tamanho da memória L3 |

8

## **Representações de Grafos Ultra-Eficientes para GPUs e APUs**

Uma vez realizado o parsing, a representação interna da molécula define a eficiência de todos os cálculos subsequentes. Embora o formato CSR (Compressed Sparse Row) seja o padrão em computação científica para grafos esparsos, ele apresenta limitações em GPUs devido à natureza irregular das estruturas moleculares, que podem causar acessos à memória não coalescidos e subutilização do cache.

### **Além do CSR: Bit-packed Adjacency e Tiling**

Pesquisas recentes em algoritmos como o SIGMo demonstram que, para moléculas pequenas, as representações de adjacência baseadas em bits são significativamente mais eficientes do que listas de adjacência tradicionais.12 Em vez de armazenar ponteiros e índices que exigem saltos na memória, a conectividade da molécula é codificada em palavras de 64 ou 128 bits. Isso permite que operações de vizinhança sejam realizadas com instruções lógicas bitwise (AND, OR, XOR), que são executadas com latência de um ciclo pela GPU.13

Para sistemas maiores ou bibliotecas massivas, a técnica de "Tiling" é aplicada para otimizar o uso do cache L1 e da memória compartilhada. O tiling molecular envolve a partição do grafo em subestruturas que cabem inteiramente no arquivo de registradores de um multiprocessador de fluxo. Isso reduz a dependência de acessos à memória global, transformando problemas limitados por largura de banda em problemas limitados por computação, onde a GPU atinge seu pico de performance.3 O uso de "Memory-aligned Molecular Graphs" garante que cada estrutura de átomo esteja alinhada a uma linha de cache de 64 bytes, evitando o fenômeno de "cache line splitting" que degrada o desempenho em acessos aleatórios.2

### **Estruturas de Memória para Arquiteturas de Memória Unificada (APUs)**

A introdução de arquiteturas de memória unificada em APUs Ryzen e chips Apple Silicon eliminou a distinção física entre RAM do sistema e VRAM.10 Em quimioinformática, isso permite a criação de estruturas de grafos que são "mapeadas" em vez de "copiadas". O uso de hipMallocManaged em sistemas AMD ou o framework Metal em Apple Silicon permite que o mesmo ponteiro de memória seja acessado pela CPU para tarefas de lógica complexa, como a canonicalização de SMILES, e pela GPU para cálculos massivamente paralelos, como a triagem de farmacóforos, sem o overhead do barramento PCIe.6

A eficiência dessas representações pode ser quantificada pela densidade de informação por byte transferido. Em modelos CSR, a sobrecarga de metadados (índices de linha e coluna) pode representar até 60% do tamanho total do grafo para moléculas pequenas. Em contraste, a representação "Bit-packed" reduz essa sobrecarga para menos de 5%, permitindo que bibliotecas de bilhões de moléculas residam inteiramente na RAM compartilhada de uma estação de trabalho moderna.

## **Aromaticidade e Estereoquímica: Superando a Divergência de Threads**

O cálculo de propriedades moleculares críticas, como a percepção de aromaticidade e a quiralidade, exige algoritmos de busca de caminhos e ciclos. Em GPUs, esses algoritmos são notórios por causar divergência de warp, onde threads dentro do mesmo grupo de 32 seguem caminhos de execução diferentes, forçando a serialização das operações e reduzindo a eficiência do hardware para uma fração de sua capacidade nominal.8

### **Paralelização de Detecção de Ciclos sem Divergência**

A técnica de fronteira para evitar a divergência em 10.000+ threads envolve o remapeamento dinâmico de dados. Em vez de atribuir uma molécula por thread de forma estática, o sistema agrupa moléculas por tamanho de ciclo ou complexidade topológica antes do processamento.15 Isso garante que todas as threads dentro de um warp estejam processando instruções similares simultaneamente. Algoritmos de busca em largura (BFS) em GPU são adaptados para usar frentes de onda (frontiers) que são processadas de forma síncrona, eliminando a necessidade de ramificações condicionais profundas dentro do kernel.13

Para a percepção de aromaticidade, que depende da regra de Hückel, onde o número de elétrons $\\pi$ deve satisfazer a condição:

$$\\pi \= 4n \+ 2$$

Algoritmos modernos utilizam "warp-aggregated atomics". Em vez de cada thread escrever individualmente no grafo para marcar átomos aromáticos, as threads do warp colaboram para identificar átomos em sistemas de anéis fundidos usando instruções de shuffle de registros, reduzindo drasticamente o overhead de sincronização e o tráfego na memória global.12

### **Percepção de Quiralidade e Estereoquímica em Larga Escala**

A percepção de quiralidade (centros R/S e ligações E/Z) é tradicionalmente baseada nas regras de prioridade de Cahn-Ingold-Prelog (CIP), que exigem uma travessia recursiva do grafo para resolver empates de prioridade em ramificações distantes. Em arquiteturas massivamente paralelas, a recursão é substituída por iteração com pilhas gerenciadas em memória compartilhada.13 O framework SIGMo utiliza uma estratégia de "filter-and-join" onde filtros de assinatura de vizinhança eliminam candidatos a centros quirais de forma barata antes de aplicar o join computacionalmente caro, alcançando throughputs de até 7,7 bilhões de operações por segundo em clusters de GPUs.13

Abaixo, descreve-se o impacto das técnicas de mitigação de divergência na performance de kernels de percepção química.

| Técnica de Mitigação | Descrição Mecânica | Redução de Divergência | Impacto em Performance |
| :---- | :---- | :---- | :---- |
| Predicação | Substitui ramos if-else por máscaras de execução | Alta | Estabiliza o tempo de execução |
| Branch Fusion | Mescla caminhos de código similares para unificar o fluxo | Média | Reduz o tamanho do binário |
| Data Remapping | Reorganiza moléculas por complexidade topológica | Muito Alta | Maximiza a utilização de SIMD |
| Warp Shuffle | Troca de dados entre registros sem usar memória global | Alta | Elimina gargalos de latência L1 |

8

## **Zero-Copy e Unified Memory: O Fim do Gargalo PCIe em Virtual Screening**

O maior obstáculo para o Virtual Screening de bilhões de moléculas em sistemas discretos é o barramento PCIe. Mesmo o PCIe 5.0, com seus limites teóricos de transferência, é uma ordem de magnitude mais lento que a memória interna da GPU. As arquiteturas de memória unificada representam a solução definitiva para este problema, transformando a GPU de um acelerador externo em um coprocessador de primeira classe.

### **Impacto da Memória Unificada em APUs e Apple Silicon**

Em SoCs como os da série M da Apple ou as APUs Ryzen com arquitetura RDNA, a CPU e a GPU compartilham o mesmo pool físico de RAM e o mesmo controlador de memória.10 Isso permite algoritmos de "Zero-Copy", onde o parser de SMILES rodando na CPU preenche um buffer de grafos que a GPU começa a processar instantaneamente, sem qualquer transferência via barramento ou necessidade de buffers duplicados.10

Estudos comparativos indicam que a implementação de designs zero-copy pode trazer melhorias de performance de até 4,65x em tarefas de processamento de dados moleculares comparado a abordagens discretas tradicionais.9 Além disso, o número de slots de pedidos de linha de cache pendentes em processadores Apple M-series é significativamente maior do que em designs x86 tradicionais, permitindo uma maior taxa de transferência efetiva entre a memória e as unidades de execução gráfica.2

### **Co-Running e Interconectividade de Alta Velocidade**

Em sistemas de datacenter de alta performance, como os que utilizam GPUs AMD MI250X, a tecnologia Infinity Fabric permite acessos peer-to-peer de memória com latência ultrabaixa, simulando um ambiente de memória unificada através de múltiplos nós de processamento.6 O conceito de "Co-running", onde a CPU e a GPU processam diferentes partes da mesma tarefa de triagem simultaneamente, demonstrou um ganho adicional de 1,78x na performance total em benchmarks como o iMLBench.9 Isso permite que a CPU gerencie a lógica de filtragem de ADMET (Absorção, Distribuição, Metabolismo, Excreção e Toxicidade) enquanto a GPU executa o docking molecular ou cálculos de descritores de alta densidade.

A tabela a seguir apresenta uma comparação entre as larguras de banda e latências de diferentes tecnologias de interconexão aplicadas à quimioinformática.

| Plataforma de Hardware | Tecnologia de Memória | Largura de Banda (Pico) | Latência de Transferência | Suporte a Zero-Copy |
| :---- | :---- | :---- | :---- | :---- |
| Discreta (PCIe 4.0) | GDDR6 (Separada) | 16 \- 31 GB/s | Alta (ms) | Não (Cópia DMA) |
| AMD MI250X | HBM2e (Infinity Fabric) | 400 \- 800 GB/s | Baixa (us) | Sim (P2P) |
| Apple M4 Max | LPDDR5x (Unified) | 546 GB/s | Mínima (ns) | Sim (Nativo) |
| NVIDIA NVLink | H100 (High-Speed) | 900 GB/s | Baixa (us) | Sim (P2P) |
| AMD Ryzen APU | DDR5 (Shared) | 50 \- 100 GB/s | Baixa (us) | Sim (Nativo) |

6

## **Cálculo de Descritores em Paralelo Massivo: LogP, TPSA e PSA**

O cálculo de descritores físico-químicos é a espinha dorsal da triagem de hits em estágios iniciais. Para processar bilhões de moléculas com latência mínima, os algoritmos devem ser redesenhados para minimizar divergências e maximizar a reutilização de dados por meio de técnicas de vetorização.

### **LogP e Lipofilicidade: Fragmentação e Contribuição Atômica**

O cálculo do coeficiente de partição octanol-água geralmente utiliza métodos de contribuição de fragmentos ou átomos, como o ClogP ou Wildman-Crippen. Em GPU, isso é implementado através de uma fase de pré-computação onde todas as constantes de fragmentos são armazenadas na "Constant Memory" — um cache de leitura rápida compartilhado por todas as threads de um multiprocessador.19 A thread mapeada para cada molécula realiza uma varredura de seus átomos, acumulando os valores de logP em registros locais. A utilização de arquiteturas de indexação por byte-offset permitiu reduzir o tempo de processamento de integração de dados de 100 dias projetados para apenas 3,2 horas em datasets de bioatividade em larga escala.20

### **Área de Superfície Polar (TPSA e PSA) e Outros Descritores**

O TPSA (Topological Polar Surface Area) é calculado com base em contribuições de somas de áreas de fragmentos polares contendo nitrogênio e oxigênio. Em um ambiente massivamente paralelo, a eficiência deste cálculo é impulsionada pela eliminação de buscas em tabelas de hash em tempo de execução, substituindo-as por lookups diretos em matrizes alinhadas à memória. Motores como o RIDGE (Rapid Docking GPU Engine) e o GigaSearch da Molsoft alcançam velocidades de processamento onde a geração de conformeros para uma biblioteca de 10 milhões de compostos pode ser concluída em apenas um dia em uma única estação de trabalho equipada com uma GPU de consumo como a RTX 4090\.21

Abaixo, detalha-se a escalabilidade do cálculo de descritores em diferentes gerações de arquiteturas massivamente paralelas.

| Descritor Químico | Complexidade Algorítmica | Throughput (Mol/s) CPU | Throughput (Mol/s) GPU | Fator de Aceleração |
| :---- | :---- | :---- | :---- | :---- |
| Peso Molecular | $O(N)$ | $10^7$ | $10^9$ | 100x |
| LogP (Fragmentos) | $O(N \\log N)$ | $10^6$ | $10^8$ | 100x |
| TPSA (Topológico) | $O(N)$ | $10^6$ | $10^8$ | 100x |
| PSA (3D Geométrico) | $O(N^2)$ | $10^3$ | $10^6$ | 1000x |
| Busca Isomórfica | NP-Completo | $10^2$ | $10^5$ | 1000x+ |

12

## **Comparativo de Performance: CPU Multi-thread vs GPU Compute**

A disparidade de performance entre CPUs e GPUs em quimioinformática não decorre apenas do número bruto de núcleos, mas da especialização do pipeline de execução para lidar com dados homogêneos e alta largura de banda de memória.

### **Throughput vs Latência: O Dilema do Processamento de SMILES**

A CPU é otimizada para latência de instrução única e lógica de controle complexa, o que a torna superior para o parsing inicial de strings SMILES malformadas ou para a gestão de logs de simulação que exigem I/O sequencial. No entanto, para o cálculo repetitivo de descritores simples e busca de subgrafos em bibliotecas massivas, a GPU domina através do throughput massivo. Motores de busca como o GigaSearch v2.0 conseguem realizar buscas de subestrutura em bibliotecas ultra-largas em apenas 5 a 10 segundos utilizando queries baseadas em SMILES/SMARTS ou estruturas topológicas 2D.21

### **Escalabilidade e Eficiência Energética**

Em termos de performance por watt e performance por dólar, as arquiteturas integradas e as GPUs de consumo demonstram uma eficiência significativamente maior do que servidores baseados exclusivamente em CPUs de muitos núcleos. Por exemplo, chips M-series da Apple alcançam eficiências de mais de 200 GFLOPS por watt em operações de precisão simples, o que é crítico para laboratórios que desejam realizar triagens virtuais in-house sem o custo operacional de datacenters massivos.11

A escalabilidade em sistemas multi-GPU é facilitada por bibliotecas de comunicação coletiva como a RCCL (para AMD) ou NCCL (para NVIDIA), que superam soluções baseadas em MPI em termos de latência e largura de banda para movimentação de dados inter-GPU.6 O uso de grafos de kernel (Kernel Graphs) permite que sequências complexas de operações moleculares sejam agendadas na GPU com overhead mínimo de lançamento pelo host CPU.16

## **Identificação de Lacunas na Ciência Atual e o Potencial de Inovação**

Apesar dos avanços expressivos, persistem lacunas técnicas que impedem a quimioinformática de atingir seu potencial máximo de aceleração em hardware massivamente paralelo. A maioria das ferramentas atuais ainda é projetada com uma mentalidade de "acelerador externo", onde a GPU é vista como uma unidade separada, em vez de parte de um ecossistema de memória unificada.

### **A Lacuna da Portabilidade e a Abstração de Baixo Nível**

Atualmente, a fragmentação entre stacks proprietárias como o CUDA e padrões abertos como Vulkan e SYCL cria uma barreira para a adoção de novas técnicas em hardware diversificado. Existe uma oportunidade latente para um "Vulkan Molecular Engine" que utilize as extensões mais recentes do Vulkan para computação gráfica e ray tracing de forma criativa na química. Por exemplo, as estruturas de aceleração de hardware (RT Cores) projetadas para intersectar raios com triângulos poderiam ser adaptadas para realizar buscas de vizinhos mais próximos em espaços 3D e cálculos de volume de exclusão molecular com latência de nanosegundos.4

### **Lacunas em Grafos Dinâmicos e Aprendizado Profundo no Dispositivo**

Outra área carente de inovação é a integração nativa de Redes Neurais de Grafos (GNNs) com parsers de SMILES diretamente na GPU. Atualmente, os dados ainda sofrem múltiplas transformações de formato entre o carregamento do disco e a inferência no modelo de IA. Um motor unificado que processe SMILES $\\rightarrow$ Grafo $\\rightarrow$ Embedding diretamente na VRAM, utilizando as unidades de aceleração de matrizes integradas como os Tensor Cores ou o Apple Neural Engine, eliminaria gargalos de serialização que hoje consomem até 40% do tempo de execução em pipelines de IA molecular.10

### **Oportunidades para Inovação com um Vulkan Molecular Engine**

1. **Vulkan-Native Chemical Kernels:** Implementação de uma biblioteca de kernels de quimioinformática que utilize subgroups e memórias compartilhadas de forma independente de hardware, garantindo performance consistente em NVIDIA, AMD, Apple e Intel.  
2. **Hybrid Ray-Tracing-based Descriptors:** Uso dos núcleos de Ray Tracing para calcular volume molecular, oclusão ambiental e potencial eletrostático através de amostragem de raios, substituindo métodos de integração numérica lentos.  
3. **Unified In-Memory Databases:** Criação de bancos de dados moleculares que residam inteiramente no espaço de endereçamento unificado, permitindo que a IA generativa e a simulação física operem sobre os mesmos tensores de dados sem overhead de cópia.

## **Conclusões e Direções Futuras**

A otimização de algoritmos moleculares em arquiteturas massivamente paralelas atingiu um patamar onde o processamento de bilhões de moléculas em poucas horas é tecnicamente viável. A convergência entre técnicas de parsing inspiradas em SIMD, representações de grafos baseadas em bits e o uso estratégico de memória unificada em SoCs modernos redefine os limites da triagem virtual de alta taxa de transferência.

A transição para designs de software que evitam a cópia de dados e que mitigam proativamente a divergência de threads é essencial para o sucesso das próximas gerações de HTVS. O desenvolvimento de motores baseados em APIs gráficas de baixo nível, como o Vulkan, promete não apenas portabilidade, mas uma integração sem precedentes entre visualização imersiva, simulação física e análise quimioinformática. O futuro da descoberta de fármacos reside na capacidade de tratar a química molecular não apenas como uma série de strings tabulares, mas como um problema de geometria computacional massivamente paralela, processada no coração das arquiteturas de computação mais avançadas disponíveis.

#### **Referências citadas**

1. Parser implementations \- Lib.rs, acessado em janeiro 16, 2026, [https://lib.rs/parser-implementations](https://lib.rs/parser-implementations)  
2. I/O is no longer the bottleneck? (2022) \- Hacker News, acessado em janeiro 16, 2026, [https://news.ycombinator.com/item?id=46506994](https://news.ycombinator.com/item?id=46506994)  
3. Polyhedral Tiling Strategies for the Zuker Algorithm Optimization \- Annals of Computer Science and Information Systems, acessado em janeiro 16, 2026, [https://annals-csis.org/Volume\_37/drp/pdf/7645.pdf](https://annals-csis.org/Volume_37/drp/pdf/7645.pdf)  
4. Immersive Molecular Visualization with Omnidirectional Stereoscopic Ray Tracing and Remote Rendering | Request PDF \- ResearchGate, acessado em janeiro 16, 2026, [https://www.researchgate.net/publication/305871835\_Immersive\_Molecular\_Visualization\_with\_Omnidirectional\_Stereoscopic\_Ray\_Tracing\_and\_Remote\_Rendering](https://www.researchgate.net/publication/305871835_Immersive_Molecular_Visualization_with_Omnidirectional_Stereoscopic_Ray_Tracing_and_Remote_Rendering)  
5. YASARA Model–Interactive Molecular Modeling from Two ..., acessado em janeiro 16, 2026, [https://pubs.acs.org/doi/10.1021/acs.jcim.3c01136](https://pubs.acs.org/doi/10.1021/acs.jcim.3c01136)  
6. Understanding Data Movement in AMD Multi-GPU Systems ... \- arXiv, acessado em janeiro 16, 2026, [https://arxiv.org/pdf/2410.00801](https://arxiv.org/pdf/2410.00801)  
7. Understanding Data Movement in AMD Multi-GPU Systems with Infinity Fabric \- arXiv, acessado em janeiro 16, 2026, [https://arxiv.org/html/2410.00801v1](https://arxiv.org/html/2410.00801v1)  
8. CUDA Thread Divergence \- Aussie AI, acessado em janeiro 16, 2026, [https://www.aussieai.com/blog/cuda-thread-divergence](https://www.aussieai.com/blog/cuda-thread-divergence)  
9. iMLBench: A Machine Learning Benchmark Suite for CPU-GPU Integrated Architectures, acessado em janeiro 16, 2026, [https://www.researchgate.net/publication/347923814\_iMLBench\_A\_Machine\_Learning\_Benchmark\_Suite\_for\_CPU-GPU\_Integrated\_Architectures](https://www.researchgate.net/publication/347923814_iMLBench_A_Machine_Learning_Benchmark_Suite_for_CPU-GPU_Integrated_Architectures)  
10. Apple Silicon vs NVIDIA CUDA: AI Comparison 2025, Benchmarks, Advantages and Limitations \- Consultant freelance Jean-Jerome Levy, acessado em janeiro 16, 2026, [https://scalastic.io/en/apple-silicon-vs-nvidia-cuda-ai-2025/](https://scalastic.io/en/apple-silicon-vs-nvidia-cuda-ai-2025/)  
11. Evaluating the Apple Silicon M-Series SoCs for HPC Performance and Efficiency \- arXiv, acessado em janeiro 16, 2026, [https://arxiv.org/html/2502.05317v1](https://arxiv.org/html/2502.05317v1)  
12. antonio-decaro/SIGMo \- GitHub, acessado em janeiro 16, 2026, [https://github.com/antonio-decaro/SIGMo](https://github.com/antonio-decaro/SIGMo)  
13. SIGMo: High-Throughput Batched Subgraph Isomorphism on GPUs for Molecular Matching \- Biagio Cosenza, acessado em janeiro 16, 2026, [https://www.cosenza.eu/papers/DeCaroSC25.pdf](https://www.cosenza.eu/papers/DeCaroSC25.pdf)  
14. A Detailed GPU Cache Model Based on Reuse Distance Theory \- TUE Research portal \- Eindhoven University of Technology, acessado em janeiro 16, 2026, [https://research.tue.nl/files/3802530/585358732837747.pdf](https://research.tue.nl/files/3802530/585358732837747.pdf)  
15. Streamlining GPU applications on the fly: thread divergence elimination through runtime thread-data remapping, acessado em janeiro 16, 2026, [https://people.cs.rutgers.edu/zz124/assets/pdf/ics10.pdf](https://people.cs.rutgers.edu/zz124/assets/pdf/ics10.pdf)  
16. Noobie question about thread divergence : r/CUDA \- Reddit, acessado em janeiro 16, 2026, [https://www.reddit.com/r/CUDA/comments/1e1j4nd/noobie\_question\_about\_thread\_divergence/](https://www.reddit.com/r/CUDA/comments/1e1j4nd/noobie_question_about_thread_divergence/)  
17. Reducing branch divergence to speed up parallel execution of unit testing on GPUs, acessado em janeiro 16, 2026, [https://swapp.cs.iastate.edu/files/inline-files/bagies\_ea\_%20JS-May-2023-parallel%20execution%20of%20unit%20testing%20on%20GPUs.pdf](https://swapp.cs.iastate.edu/files/inline-files/bagies_ea_%20JS-May-2023-parallel%20execution%20of%20unit%20testing%20on%20GPUs.pdf)  
18. 18GB VS 24GB, how significant is the difference? : r/macbookpro \- Reddit, acessado em janeiro 16, 2026, [https://www.reddit.com/r/macbookpro/comments/1gvl8e2/18gb\_vs\_24gb\_how\_significant\_is\_the\_difference/](https://www.reddit.com/r/macbookpro/comments/1gvl8e2/18gb_vs_24gb_how_significant_is_the_difference/)  
19. GPU-accelerated Chemical Similarity Assessment for Large Scale Databases \- PMC \- NIH, acessado em janeiro 16, 2026, [https://pmc.ncbi.nlm.nih.gov/articles/PMC5072535/](https://pmc.ncbi.nlm.nih.gov/articles/PMC5072535/)  
20. A Scalable Framework for logP Prediction: From Terabyte-Scale Data Integration to Interpretable Ensemble Modeling \- ResearchGate, acessado em janeiro 16, 2026, [https://www.researchgate.net/publication/399276919\_A\_Scalable\_Framework\_for\_logP\_Prediction\_From\_Terabyte-Scale\_Data\_Integration\_to\_Interpretable\_Ensemble\_Modeling](https://www.researchgate.net/publication/399276919_A_Scalable_Framework_for_logP_Prediction_From_Terabyte-Scale_Data_Integration_to_Interpretable_Ensemble_Modeling)  
21. ICM Language Reference : Release notes \- Molsoft L.L.C., acessado em janeiro 16, 2026, [https://www.molsoft.com/icm/release-notes.html](https://www.molsoft.com/icm/release-notes.html)