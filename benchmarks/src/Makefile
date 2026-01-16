# ==============================================================================
# LIBSML BENCHMARK SUITE
# ==============================================================================
# Este Makefile separa claramente as etapas de Compilação, Performance e Validação.
#
# Uso:
#   make help             -> Mostra este menu de ajuda
#   make all              -> Compila todos os binários C
#   make perf-full-all    -> Roda TODOS os benchmarks C na base COMPLETA (Demorado)
#   make perf-full-omp    -> Roda apenas o OpenMP (mais rápido) na base COMPLETA
#   make compare-rdkit    -> Roda validação via Python (Lento - compara com RDKit)
# ==============================================================================

# --- Configurações do Compilador ---
CC        = gcc
CFLAGS    = -Wall -Wextra -std=c99 -O3 -march=native -I../../include
LDFLAGS   = -lm
OMP_FLAGS = -fopenmp

# --- Datasets ---
# Base pequena para sanity check
DATASET_SMALL = ../datasets/chembl/chembl_small_10k.csv
# Base completa para teste real de carga
DATASET_FULL  = ../datasets/chembl/chembl_smiles_only.txt

# --- Binários ---
BIN_MALLOC = benchmark_stdin_malloc
BIN_ARENA  = benchmark_stdin_batch
BIN_OMP    = benchmark_stdin_omp
BIN_HYBRID = benchmark_hybrid_full

TARGETS = $(BIN_MALLOC) $(BIN_ARENA) $(BIN_OMP) $(BIN_HYBRID)

# ==============================================================================
# REGRAS DE COMPILAÇÃO
# ==============================================================================

all: $(TARGETS)
	@echo "✓ Todos os binários compilados com sucesso."

$(BIN_MALLOC): benchmark_stdin_malloc.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_ARENA): benchmark_stdin_batch.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_OMP): benchmark_stdin_omp.c
	$(CC) $(CFLAGS) $(OMP_FLAGS) -o $@ $< $(LDFLAGS)

$(BIN_HYBRID): benchmark_hybrid_full.c
	$(CC) $(CFLAGS) -I../../vme/include $(OMP_FLAGS) -o $@ $< ../../vme/src/vme_core.c ../../vme/src/vme_bridge.c ../../vme/src/vme_swar.c ../../vme/src/vme_scanner.c $(LDFLAGS) -lvulkan

# ==============================================================================
# REGRAS DE PERFORMANCE (C PURO - BASE COMPLETA)
# ==============================================================================

# Roda TODOS os métodos na base completa (para gerar relatório comparativo)
perf-full-all: all
	@echo ""
	@echo "🔥 INICIANDO BENCHMARK COMPLETO (Base Full) 🔥"
	@echo "Arquivo: $(DATASET_FULL)"
	@echo "------------------------------------------------"
	@echo "1/3 Rodando BASELINE (Malloc Single-Thread)..."
	@time cat $(DATASET_FULL) | ./$(BIN_MALLOC) > /dev/null
	@echo "------------------------------------------------"
	@echo "2/3 Rodando ARENA (Otimizado Single-Thread)..."
	@time cat $(DATASET_FULL) | ./$(BIN_ARENA) > /dev/null
	@echo "------------------------------------------------"
	@echo "3/3 Rodando OPENMP (Multi-Thread)..."
	@time cat $(DATASET_FULL) | ./$(BIN_OMP) > /dev/null
	@echo "------------------------------------------------"
	@echo "✅ Benchmark finalizado."

# Roda apenas o método mais rápido na base completa
perf-full-omp: $(BIN_OMP)
	@echo ""
	@echo "🚀 Rodando OPENMP (Multi-Core) na Base Full..."
	@time cat $(DATASET_FULL) | ./$(BIN_OMP) > /dev/null

# ==============================================================================
# REGRAS DE VALIDAÇÃO (PYTHON / RDKIT)
# ==============================================================================

# Roda scripts Python para validar precisão numérica contra o RDKit
compare-rdkit: all
	@echo ""
	@echo "🧪 Iniciando Validação Cruzada com RDKit..."
	@echo "Aviso: Isso é lento pois invoca o Python para cada lote."
	cd ../tools && python3 benchmark_molecular_properties.py

# ==============================================================================
# UTILITÁRIOS
# ==============================================================================

clean:
	rm -f $(TARGETS)
	rm -rf ../results/*

help:
	@echo "Comandos disponíveis:"
	@echo "  make all            - Compila os binários (não executa nada)"
	@echo "  make perf-full-all  - Roda Malloc, Arena e OpenMP na base FULL"
	@echo "  make perf-full-omp  - Roda SÓ o OpenMP na base FULL (Otimizado)"
	@echo "  make compare-rdkit  - Roda testes de precisão (Python/RDKit)"
	@echo "  make clean          - Limpa binários e resultados"

.PHONY: all clean help perf-full-all perf-full-omp compare-rdkit
