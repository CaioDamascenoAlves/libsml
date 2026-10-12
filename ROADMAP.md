# ROADMAP - libsml

Este roadmap define a trajetória do `libsml` de um parser acadêmico para o motor de quimioinformática mais rápido do mundo.

## 2025 Q4: Fundamentos e Robustez (Concluído) ✅
- **Meta**: 100% de compatibilidade com ChEMBL e algoritmos de grafos.
- **Marcos**:
  - [x] Parser CSR (Compressed Sparse Row) de alto desempenho.
  - [x] Detecção de anéis (SSSR) e Aromaticidade.
  - [x] Suporte completo a Isótopos e Estereoquímica E/Z.

## 2026 Q1: A Era da Performance Extrema (Atual) 🚀
- **Meta**: Superar 10M mol/s e domar aceleração por GPU.
- **Marcos**:
  - [x] **VME (Vulkan Molecular Engine)**: Cálculo paralelo de propriedades.
  - [x] **SWAR Tokenization**: 17.28M mol/s atingidos via AVX2.
  - [x] **Parallel IO Scan**: Fim do gargalo de leitura (100M mol/s scan).
  - [x] **API de Multi-Propriedades**: Expor LogP/TPSA/MW em despacho único.

## 2026 Q1-Q2: Inteligência Molecular 🧠

### Por Que BitNet 1.58-bit?

**Problema**: Modelos tradicionais (RDKit + TensorFlow FP32) processam apenas ~50K moléculas/segundo, 340x mais lento que nosso parser.

**Solução**: BitNet 1.58-bit (Microsoft Research, 2024-2026) usa pesos ternários `{-1, 0, +1}`, substituindo multiplicação-acumulação FP32 por operações XNOR+Popcount, atingindo:
- **16x redução de memória** (4 bytes → 2 bits/peso)
- **20-100x speedup** via vetorização AVX2
- **50x energia eficiente** (eliminação de FPUs)
- **AUC-ROC >0.83** em Tox21 (vs 0.85 FP32, trade-off aceitável)

**Oportunidade Única**: Nenhuma biblioteca combina tokenização SIMD (~17.6M mol/s) + parse→CSR (5.3M mol/s, 12 threads) + GNN ternária. Potencial de publicação SBC 2026 e liderança em high-performance cheminformatics.

### Marcos de Implementação

- **Meta**: Inferência de Redes Neurais de Grafos (GNN) em escala de bilhões.
- **Status**: **EM ANDAMENTO** (Plano detalhado: `design/plans/2026-01-20-gnn-bitnet-implementation.md`)
- **Timeline**: 9 semanas (2026-01-20 a 2026-03-23)
- **Marcos**:
  - [ ] **Sprint 1 (1 sem)**: Zero-Copy Connectivity - Extração de bonds via SIMD bit-scanning
  - [ ] **Sprint 2 (1 sem)**: Message Passing Shader - Agregação de grafos em Vulkan compute
  - [ ] **Sprint 3 (2 sem)**: 1.58-bit GNN - Ternary MatMul com AVX2 XNOR/Popcount
  - [ ] **Sprint 4 (2 sem)**: End-to-End Pipeline - Tox21 training + validação (AUC-ROC >0.85)
  - [ ] **Sprint 5 (1 sem)**: Real-time Toxicity Screening - 5M+ predições/s em ZINC20
  - [ ] **Buffer (2 sem)**: Paper writing para SBC 2026

### Arquitetura Híbrida CPU-GPU

**Decisão**: Combinar Vulkan compute (message passing paralelo) + AVX2 CPU (ternary matmul).

**Rationale**:
- GPU ideal para agregação de grafos (milhares de nós/segundo)
- CPU superior para popcount (AVX2 `_mm256_popcnt_epi64()` > GPU warp divergence)
- APU Ryzen 5500U com unified memory elimina overhead de transferência PCIe

## 2026 Q3: Escala Global e Indústria 🌍
- **Meta**: Processamento de 100M mol/s e integração com Big Data.
- **Marcos**:
  - [ ] **Huge Dataset Support**: Processar ZINC20 (1B+ mols) em < 1 minuto.
  - [ ] **DDR5/PCIe 5.0 Optimization**: Explorar largura de banda de hardware de última geração.
  - [ ] **Python/Rust Bindings**: Trazer a performance do C para ecossistemas modernos.

---

> "In bits we trust, in vectors we process." ⚡
