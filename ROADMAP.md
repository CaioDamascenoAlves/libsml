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
  - [ ] **API de Multi-Propriedades**: Expor LogP/TPSA/MW em despacho único.

## 2026 Q2: Inteligência Molecular 🧠
- **Meta**: Inferência de Redes Neurais de Grafos (GNN) em escala de bilhões.
- **Marcos**:
  - [ ] **1.58-bit GNN**: Implementar arquitetura de rede neural ternária.
  - [ ] **Real-time Toxicity Screening**: Predição de toxicidade a 5M+ mol/s.
  - [ ] **Zero-Copy Connectivity**: Extração de ligações (bonds) via SIMD.

## 2026 Q3: Escala Global e Indústria 🌍
- **Meta**: Processamento de 100M mol/s e integração com Big Data.
- **Marcos**:
  - [ ] **Huge Dataset Support**: Processar ZINC20 (1B+ mols) em < 1 minuto.
  - [ ] **DDR5/PCIe 5.0 Optimization**: Explorar largura de banda de hardware de última geração.
  - [ ] **Python/Rust Bindings**: Trazer a performance do C para ecossistemas modernos.

---

> "In bits we trust, in vectors we process." ⚡
