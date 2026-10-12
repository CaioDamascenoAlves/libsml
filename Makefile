# Makefile para libsml
# Facilita compilação de testes, benchmarks, documentação e papers

CC = gcc
EXTRA_CFLAGS ?=
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2 -Iinclude -D_POSIX_C_SOURCE=200809L $(EXTRA_CFLAGS)
# -fno-sanitize-recover=all: any UBSan report aborts the test (non-zero exit)
TESTFLAGS = -g -fsanitize=address -fsanitize=undefined -fno-sanitize-recover=all
BENCHFLAGS = -O3 -march=native -DNDEBUG -flto

# Directories
SRC_DIR = src
TEST_DIR = tests/unit
BENCH_DIR = benchmarks/src
DOCS_DIR = docs
PAPERS_DIR = papers

# Output directories
BUILD_DIR = build
TEST_BUILD = $(BUILD_DIR)/tests
BENCH_BUILD = $(BUILD_DIR)/benchmarks

# Core source files

# Targets
.PHONY: all test bench docs papers clean help memcheck coverage

all: test

# ===== UNIT TESTS =====
# OBS: libsml is header-only; each test includes the headers directly and
# compiles its own translation unit (no separate core sources to link).
test: test-main test-stereo test-i18n test-valence test-isotopes test-sssr test-pagerank test-betweenness test-entropy test-substructure test-degree-closeness test-graph-entropy test-clustering test-communities test-shortest-paths test-hybridization test-cip test-logp test-flags test-ez-stereo test-boron test-rare-metals test-fast-parse test-multifragment test-tpsa test-lipinski test-parser-multigraph test-rings test-ring-internal test-sssr-fused test-rings-rdl test-rings-invariance test-rings-alloc test-rings-aromatic test-rings-aromatic-cap

test-fast-parse:
	@echo "=== Building Fast-Parse Default Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_fast_parse $(TEST_DIR)/test_fast_parse.c -lm
	@echo "=== Running Fast-Parse Default Tests ==="
	@$(TEST_BUILD)/test_fast_parse

test-main:
	@echo "=== Building Main Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_main $(TEST_DIR)/test_main.c -lm
	@echo "=== Running Main Tests ==="
	@$(TEST_BUILD)/test_main

test-multifragment:
	@echo "=== Building Multi-fragment SMILES Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_multifragment $(TEST_DIR)/test_multifragment.c -lm
	@echo "=== Running Multi-fragment SMILES Tests ==="
	@$(TEST_BUILD)/test_multifragment

test-rings:
	@echo "=== Building Ring Perception Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings $(TEST_DIR)/test_rings.c -lm
	@echo "=== Running Ring Perception Tests ==="
	@$(TEST_BUILD)/test_rings

test-rings-invariance:
	@echo "=== Building Ring Invariance Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings_invariance $(TEST_DIR)/test_rings_invariance.c -lm
	@echo "=== Running Ring Invariance Tests ==="
	@$(TEST_BUILD)/test_rings_invariance

test-rings-alloc:
	@echo "=== Building Ring Allocation-Failure Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings_alloc $(TEST_DIR)/test_rings_alloc.c -lm
	@echo "=== Running Ring Allocation-Failure Tests ==="
	@$(TEST_BUILD)/test_rings_alloc

test-rings-rdl:
	@echo "=== Building RingDecomposerLib Regression Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings_rdl $(TEST_DIR)/test_rings_rdl.c -lm
	@echo "=== Running RingDecomposerLib Regression Tests ==="
	@$(TEST_BUILD)/test_rings_rdl

test-rings-aromatic:
	@echo "=== Building test-rings-aromatic ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings_aromatic $(TEST_DIR)/test_rings_aromatic.c -lm
	@echo "=== Running test-rings-aromatic ==="
	@$(TEST_BUILD)/test_rings_aromatic

test-rings-aromatic-cap:
	@echo "=== Building test-rings-aromatic-cap ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rings_aromatic_cap $(TEST_DIR)/test_rings_aromatic_cap.c -lm
	@echo "=== Running test-rings-aromatic-cap ==="
	@$(TEST_BUILD)/test_rings_aromatic_cap

test-sssr-fused:
	@echo "=== Building SSSR Fused Ring Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_sssr_fused $(TEST_DIR)/test_sssr_fused.c -lm
	@echo "=== Running SSSR Fused Ring Tests ==="
	@$(TEST_BUILD)/test_sssr_fused

test-ring-internal:
	@echo "=== Building Ring Internals Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_ring_internal $(TEST_DIR)/test_ring_internal.c -lm
	@echo "=== Running Ring Internals Tests ==="
	@$(TEST_BUILD)/test_ring_internal

test-parser-multigraph:
	@echo "=== Building Parser Multigraph Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_parser_multigraph $(TEST_DIR)/test_parser_multigraph.c -lm
	@echo "=== Running Parser Multigraph Tests ==="
	@$(TEST_BUILD)/test_parser_multigraph

test-boron:
	@echo "=== Building Boron Support Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_boron $(TEST_DIR)/test_boron.c -lm
	@echo "=== Running Boron Support Tests ==="
	@$(TEST_BUILD)/test_boron

test-rare-metals:
	@echo "=== Building Rare-Metal Element Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_rare_metals $(TEST_DIR)/test_rare_metals.c -lm
	@echo "=== Running Rare-Metal Element Tests ==="
	@$(TEST_BUILD)/test_rare_metals

test-flags:
	@echo "=== Building Parser Flags Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_flags $(TEST_DIR)/test_flags.c -lm
	@echo "=== Running Parser Flags Tests ==="
	@$(TEST_BUILD)/test_flags

test-ez-stereo:
	@echo "=== Building E/Z Stereochemistry Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_ez_stereo $(TEST_DIR)/test_ez_stereo.c -lm
	@echo "=== Running E/Z Stereochemistry Tests ==="
	@$(TEST_BUILD)/test_ez_stereo

test-stereo:
	@echo "=== Building Stereochemistry Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_stereo $(TEST_DIR)/test_stereo.c -lm
	@echo "=== Running Stereochemistry Tests ==="
	@$(TEST_BUILD)/test_stereo

test-i18n:
	@echo "=== Building I18n & A11y Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_i18n $(TEST_DIR)/test_i18n.c -lm
	@echo "=== Running I18n & A11y Tests ==="
	@$(TEST_BUILD)/test_i18n

test-valence:
	@echo "=== Building Valence Validation Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_valence $(TEST_DIR)/test_valence.c -lm
	@echo "=== Running Valence Validation Tests ==="
	@$(TEST_BUILD)/test_valence

test-isotopes:
	@echo "=== Building Isotope Parsing Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_isotopes $(TEST_DIR)/test_isotopes.c -lm
	@echo "=== Running Isotope Parsing Tests ==="
	@$(TEST_BUILD)/test_isotopes

test-sssr:
	@echo "=== Building SSSR (Ring Perception) Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_sssr $(TEST_DIR)/test_sssr.c -lm
	@echo "=== Running SSSR Tests ==="
	@$(TEST_BUILD)/test_sssr

test-pagerank:
	@echo "=== Building PageRank Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_pagerank $(TEST_DIR)/test_pagerank.c -lm
	@echo "=== Running PageRank Tests ==="
	@$(TEST_BUILD)/test_pagerank

test-betweenness:
	@echo "=== Building Betweenness Centrality Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_betweenness $(TEST_DIR)/test_betweenness.c -lm
	@echo "=== Running Betweenness Tests ==="
	@$(TEST_BUILD)/test_betweenness

test-entropy:
	@echo "=== Building Molecular Entropy Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_entropy $(TEST_DIR)/test_entropy.c -lm
	@echo "=== Running Entropy Tests ==="
	@$(TEST_BUILD)/test_entropy

test-substructure:
	@echo "=== Building Substructure Search Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_substructure $(TEST_DIR)/test_substructure.c -lm
	@echo "=== Running Substructure Search Tests ==="
	@$(TEST_BUILD)/test_substructure

test-degree-closeness:
	@echo "=== Building Degree/Closeness Centrality Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_degree_closeness $(TEST_DIR)/test_degree_closeness.c -lm
	@echo "=== Running Degree/Closeness Tests ==="
	@$(TEST_BUILD)/test_degree_closeness

test-graph-entropy:
	@echo "=== Building Graph Entropy & Chirality Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_graph_entropy $(TEST_DIR)/test_graph_entropy.c -lm
	@echo "=== Running Graph Entropy Tests ==="
	@$(TEST_BUILD)/test_graph_entropy

test-clustering:
	@echo "=== Building Clustering Coefficient Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_clustering $(TEST_DIR)/test_clustering.c -lm
	@echo "=== Running Clustering Tests ==="
	@$(TEST_BUILD)/test_clustering

test-communities:
	@echo "=== Building Community Detection Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_communities $(TEST_DIR)/test_communities.c -lm
	@echo "=== Running Community Detection Tests ==="
	@$(TEST_BUILD)/test_communities

test-shortest-paths:
	@echo "=== Building Shortest Paths Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_shortest_paths $(TEST_DIR)/test_shortest_paths.c -lm
	@echo "=== Running Shortest Paths Tests ==="
	@$(TEST_BUILD)/test_shortest_paths

test-hybridization:
	@echo "=== Building Hybridization Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_hybridization $(TEST_DIR)/test_hybridization.c -lm
	@echo "=== Running Hybridization Tests ==="
	@$(TEST_BUILD)/test_hybridization

test-cip:
	@echo "=== Building CIP Stereochemistry Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_cip_stereochemistry $(TEST_DIR)/test_cip_stereochemistry.c -lm
	@echo "=== Running CIP Stereochemistry Tests ==="
	@$(TEST_BUILD)/test_cip_stereochemistry

test-logp:
	@echo "=== Building LogP Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_logp $(TEST_DIR)/test_logp.c -lm
	@echo "=== Running LogP Tests ==="
	@$(TEST_BUILD)/test_logp

test-tpsa:
	@echo "=== Building TPSA Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_tpsa $(TEST_DIR)/test_tpsa.c -lm
	@echo "=== Running TPSA Tests ==="
	@$(TEST_BUILD)/test_tpsa

test-lipinski:
	@echo "=== Building Lipinski Rule of Five Tests ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) $(TESTFLAGS) -o $(TEST_BUILD)/test_lipinski $(TEST_DIR)/test_lipinski.c -lm
	@echo "=== Running Lipinski Tests ==="
	@$(TEST_BUILD)/test_lipinski

# ===== BENCHMARKS =====
bench: bench-suite bench-tox21 bench-stereo bench-canon bench-valence bench-sssr bench-hybridization bench-chembl-all

bench-suite:
	@echo "=== Building Comprehensive Benchmark Suite ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_suite $(BENCH_DIR)/benchmark_suite.c -lm
	@echo "=== Running Comprehensive Benchmark Suite ==="
	@$(BENCH_BUILD)/benchmark_suite

bench-tox21:
	@echo "=== Building Tox21 Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_tox21 $(BENCH_DIR)/benchmark_tox21.c -lm
	@echo "=== Running Tox21 Benchmark ==="
	@$(BENCH_BUILD)/benchmark_tox21

bench-stereo:
	@echo "=== Building Stereochemistry Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_stereo $(BENCH_DIR)/benchmark_stereochemistry.c -lm
	@echo "=== Running Stereochemistry Benchmark ==="
	@$(BENCH_BUILD)/benchmark_stereo

bench-canon:
	@echo "=== Building Canonicalization Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_canon $(BENCH_DIR)/benchmark_canonicalization.c -lm
	@echo "=== Running Canonicalization Benchmark ==="
	@$(BENCH_BUILD)/benchmark_canon

bench-parse:
	@echo "=== Building Canonical Parse Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -fopenmp -o $(BENCH_BUILD)/benchmark_parse $(BENCH_DIR)/benchmark_parse.c -lm
	@echo "Built $(BENCH_BUILD)/benchmark_parse. Usage: benchmark_parse <dataset> [flags_hex] [threads]"

bench-valence:
	@echo "=== Building Valence Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_valence $(BENCH_DIR)/benchmark_valence.c -lm
	@echo "=== Running Valence Benchmark ==="
	@$(BENCH_BUILD)/benchmark_valence

bench-memory:
	@echo "=== Building Memory Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_memory $(BENCH_DIR)/benchmark_memory.c -lm
	@echo "=== Running Memory Benchmark ==="
	@$(BENCH_BUILD)/benchmark_memory

bench-hybridization:
	@echo "=== Building Hybridization Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_hybridization $(BENCH_DIR)/benchmark_hybridization.c -lm
	@echo "=== Running Hybridization Benchmark ==="
	@$(BENCH_BUILD)/benchmark_hybridization

bench-sssr:
	@echo "=== Building SSSR (Ring Perception) Benchmark ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -o $(BENCH_BUILD)/benchmark_sssr $(TEST_DIR)/../benchmarks/benchmark_sssr.c -lm
	@echo "=== Running SSSR Benchmark ==="
	@$(BENCH_BUILD)/benchmark_sssr

bench-chembl-all: bench-chembl-10k bench-chembl-100k bench-chembl-full bench-chembl-quick bench-chembl-debug
	@echo "=== All ChEMBL Benchmarks Completed ==="

bench-all-python:
	@echo "=== Running Unified Python Benchmark Pipeline ==="
	cd benchmarks && python3 tools/benchmark.py

# ===== CHEMBL BENCHMARKS =====
$(BENCH_BUILD)/benchmark_stdin_batch: $(BENCH_DIR)/benchmark_stdin_batch.c
	@echo "=== Building ChEMBL stdin Batch Benchmark Executable ==="
	@mkdir -p $(BENCH_BUILD)
	$(CC) $(CFLAGS) $(BENCHFLAGS) -Iinclude -o $@ $^ -lm

bench-chembl-10k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL 10k Benchmark ==="
	@mkdir -p benchmarks/results
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_small_10k.csv \
		--binary $< \
		--output benchmarks/results/chembl_10k_latest.csv
	@tail -30 benchmarks/results/chembl_10k_latest.csv
	@echo "✓ ChEMBL 10k Benchmark Finished."

bench-chembl-100k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL 100k Benchmark ==="
	@mkdir -p benchmarks/results
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_medium_100k.csv \
		--binary $< \
		--output benchmarks/results/chembl_100k_latest.csv
	@echo "✓ ChEMBL 100k Benchmark Finished."

bench-chembl-full: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL Full Druglike Benchmark ==="
	@mkdir -p benchmarks/results
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_druglike.csv \
		--binary $< \
		--output benchmarks/results/chembl_full_latest.csv

bench-chembl-quick: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL Quick Test (1000 molecules) ==="
	@mkdir -p benchmarks/results
	@head -1001 benchmarks/datasets/chembl/chembl_small_10k.csv | tail -1000 | cut -d',' -f2 | \
		./$< 2>&1 | \
		grep -E "^[0-9]" | wc -l | \
		awk '{printf "Coverage: %.1f%% (%d/1000 molecules)\n", $$1/10, $$1}'

bench-chembl-debug: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL Debug Mode (100 failures) ==="
	@mkdir -p benchmarks/results
	@python3 benchmarks/tools/debug_parser.py \
		--dataset benchmarks/datasets/chembl/chembl_small_10k.csv \
		--binary $< \
		--sample-size 100 \
		--output benchmarks/results/parser_debug_report.txt
	@cat benchmarks/results/parser_debug_report.txt


# Generate documentation
docs: docs-api docs-site

docs-api:
	@echo "=== Generating API Documentation (Doxygen) ==="
	doxygen Doxyfile

docs-site:
	@echo "=== Building Documentation Site (VitePress) ==="
	cd $(DOCS_DIR) && npm install && npm run build

# Compile LaTeX papers
papers: papers-sbc papers-thesis

papers-sbc:
	@echo "=== Compiling SBC Article ==="
	cd $(PAPERS_DIR)/sbc_article && \
		pdflatex main.tex && \
		bibtex main && \
		pdflatex main.tex && \
		pdflatex main.tex

papers-thesis:
	@echo "=== Compiling Thesis ==="
	cd $(PAPERS_DIR)/thesis && \
		pdflatex main.tex && \
		bibtex main && \
		pdflatex main.tex && \
		pdflatex main.tex

# Hardware specification report
hardware-spec:
	@echo "=== Generating Hardware Source of Truth ==="
	@echo "## Hardware Specification" > benchmarks/HARDWARE_SPEC.md
	@echo "" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **OS:** $$(cat /etc/os-release | grep PRETTY_NAME | cut -d'=' -f2 | tr -d '\"')" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **CPU:** $$(lscpu | grep 'Model name' | cut -d':' -f2 | sed 's/^[ \t]*//')" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **Cores:** $$(lscpu | grep '^CPU(s):' | awk '{print $$2}')" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **RAM:** $$(free -h | grep Mem | awk '{print $$2}')" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **GCC:** $$(gcc --version | head -n1)" >> benchmarks/HARDWARE_SPEC.md
	@echo "- **Date:** $$(date +%Y-%m-%d)" >> benchmarks/HARDWARE_SPEC.md
	@cat benchmarks/HARDWARE_SPEC.md

# Coverage report (source of truth) - FULL DATABASE
coverage-report: coverage-report-libsml-full

coverage-report-10k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL 10k Coverage Report ==="
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_small_10k.csv \
		--binary $< \
		--output benchmarks/results/chembl_10k_latest.csv

coverage-report-100k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL 100k Coverage Report ==="
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_medium_100k.csv \
		--binary $< \
		--output benchmarks/results/chembl_100k_latest.csv

coverage-report-full: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== ChEMBL FULL Coverage Report (2.5M molecules) ==="
	@echo "WARNING: Includes RDKit comparison (~6 minutes)..."
	@python3 benchmarks/tools/benchmark_chembl.py \
		--input benchmarks/datasets/chembl/chembl_druglike.csv \
		--binary $< \
		--output benchmarks/results/chembl_full_latest.csv
	@echo ""
	@echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
	@echo "Full CSV report: benchmarks/results/chembl_full_latest.csv"
	@echo "Statistics JSON: benchmarks/results/chembl_statistics_*.json"
	@echo "Failures JSON:   benchmarks/results/chembl_full_latest_failures.json"

# libsml-only coverage (FAST - no RDKit)
coverage-report-libsml-10k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== libsml Coverage: 10k molecules (fast, no RDKit) ==="
	@cut -d',' -f2 benchmarks/datasets/chembl/chembl_small_10k.csv | tail -n +2 | \
		$< 2>&1 | tee /tmp/libsml_10k.txt | \
		awk 'BEGIN {total=0; errors=0} {total++; if ($$0 == "ERROR") errors++} END {printf "Total: %d | Success: %d | Errors: %d | Coverage: %.2f%%\n", total, total-errors, errors, 100.0*(total-errors)/total}'

coverage-report-libsml-100k: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== libsml Coverage: 100k molecules (fast, no RDKit) ==="
	@cut -d',' -f2 benchmarks/datasets/chembl/chembl_medium_100k.csv | tail -n +2 | \
		$< 2>&1 | tee /tmp/libsml_100k.txt | \
		awk 'BEGIN {total=0; errors=0} {total++; if ($$0 == "ERROR") errors++} END {printf "Total: %d | Success: %d | Errors: %d | Coverage: %.2f%%\n", total, total-errors, errors, 100.0*(total-errors)/total}'

coverage-report-libsml-full: $(BENCH_BUILD)/benchmark_stdin_batch
	@echo "=== libsml Coverage: 2.5M molecules FULL (fast, no RDKit) ==="
	@echo "Extracting SMILES..."
	@cut -d',' -f2 benchmarks/datasets/chembl/chembl_druglike.csv | tail -n +2 > /tmp/chembl_full.txt
	@echo "Processing with libsml..."
	@time cat /tmp/chembl_full.txt | $< 2>&1 > /tmp/libsml_full.txt
	@echo ""
	@echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
	@awk 'BEGIN {total=0; errors=0} {total++; if ($$0 == "ERROR") errors++} END {printf "Total:    %d molecules\n", total; printf "Success:  %d molecules\n", total-errors; printf "Errors:   %d molecules\n", errors; printf "Coverage: %.3f%%\n", 100.0*(total-errors)/total}' /tmp/libsml_full.txt
	@echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
	@echo "Raw output: /tmp/libsml_full.txt"
	@echo "Input SMILES: /tmp/chembl_full.txt"

# Clean build artifacts
clean:
	@echo "=== Cleaning Build Artifacts ==="
	rm -rf $(BUILD_DIR)
	rm -f *.o *.gcov *.gcda *.gcno
	rm -rf $(DOCS_DIR)/doxygen
	rm -rf $(DOCS_DIR)/.vitepress/dist
	cd $(PAPERS_DIR)/sbc_article && rm -f *.aux *.log *.bbl *.blg main.pdf
	cd $(PAPERS_DIR)/thesis && rm -f *.aux *.log *.bbl *.blg main.pdf

# Memory leak check: Valgrind cannot run ASan binaries, so every suite from
# `make test` is rebuilt here WITHOUT sanitizers into build/memcheck/.
MEMCHECK_TESTS = test_main test_stereo test_i18n test_valence test_isotopes \
	test_sssr test_pagerank test_betweenness test_entropy test_substructure \
	test_degree_closeness test_graph_entropy test_clustering test_communities \
	test_shortest_paths test_hybridization test_cip_stereochemistry test_logp \
	test_flags test_ez_stereo test_boron test_rare_metals test_fast_parse \
	test_multifragment test_tpsa test_lipinski test_parser_multigraph test_rings test_ring_internal test_sssr_fused test_rings_rdl test_rings_invariance test_rings_alloc test_rings_aromatic test_rings_aromatic_cap
VALGRIND = valgrind -q --leak-check=full --errors-for-leak-kinds=definite,indirect --error-exitcode=1

memcheck:
	@mkdir -p $(BUILD_DIR)/memcheck
	@set -e; for t in $(MEMCHECK_TESTS); do \
		echo "=== valgrind $$t ==="; \
		$(CC) $(CFLAGS) -O1 -g -o $(BUILD_DIR)/memcheck/$$t $(TEST_DIR)/$$t.c -lm; \
		$(VALGRIND) $(BUILD_DIR)/memcheck/$$t > $(BUILD_DIR)/memcheck/$$t.out; \
	done
	@echo "=== memcheck: all suites clean ==="

# Code coverage
coverage:
	@echo "=== Generating Coverage Report ==="
	@mkdir -p $(TEST_BUILD)
	$(CC) $(CFLAGS) -fprofile-arcs -ftest-coverage -o $(TEST_BUILD)/test_main_cov $(TEST_DIR)/test_main.c -lm
	$(TEST_BUILD)/test_main_cov
	cd $(TEST_BUILD) && gcov test_main_cov-test_main.gcda
	@mv $(TEST_BUILD)/*.gcov . 2>/dev/null || true
	@echo "Coverage report generated: *.gcov"
	@ls -lh *.gcov 2>/dev/null || echo "No .gcov files found"

# Help
help:
	@echo "libsml Makefile"
	@echo ""
	@echo "Unit Tests:"
	@echo "  make test           - Run all unit tests (55 tests)"
	@echo "  make test-main      - Run main parser tests (18 tests)"
	@echo "  make test-stereo    - Run stereochemistry tests (5 tests)"
	@echo "  make test-i18n      - Run i18n & a11y tests (11 tests)"
	@echo "  make test-valence   - Run valence validation tests (21 tests)"
	@echo ""
	@echo "Benchmarks:"
	@echo "  make bench          - Run all C benchmarks"
	@echo "  make bench-tox21    - Benchmark Tox21 dataset (7,831 molecules)"
	@echo "  make bench-stereo   - Benchmark stereochemistry parsing"
	@echo "  make bench-canon    - Benchmark Morgan canonicalization"
	@echo "  make bench-valence  - Benchmark valence validation overhead"
	@echo "  make bench-memory   - Benchmark memory profiling"
	@echo "  make bench-all-python - Run unified Python pipeline (libsml vs RDKit)"
	@echo ""
	@echo "ChEMBL Benchmarks:"
	@echo "  make bench-chembl-quick  - Quick test (1,000 molecules)"
	@echo "  make bench-chembl-10k    - ChEMBL 10k benchmark"
	@echo "  make bench-chembl-100k   - ChEMBL 100k benchmark"
	@echo "  make bench-chembl-full   - Full druglike dataset"
	@echo "  make bench-chembl-debug  - Debug mode (100 failures analysis)"
	@echo ""
	@echo "Coverage Reports (libsml only):"
	@echo "  make coverage-report-libsml-10k   - Fast coverage check (10k)"
	@echo "  make coverage-report-libsml-100k  - Fast coverage check (100k)"
	@echo "  make coverage-report-libsml-full  - Fast coverage check (Full 2.5M)"
	@echo ""
	@echo "Documentation:"
	@echo "  make docs           - Generate all documentation"
	@echo "  make docs-api       - Generate API docs (Doxygen)"
	@echo "  make docs-site      - Build VitePress site"
	@echo ""
	@echo "Papers:"
	@echo "  make papers         - Compile all LaTeX papers"
	@echo "  make papers-sbc     - Compile SBC article"
	@echo "  make papers-thesis  - Compile thesis (TCC)"
	@echo ""
	@echo "Utilities:"
	@echo "  make memcheck       - Run valgrind memory leak check"
	@echo "  make coverage       - Generate code coverage report"
	@echo "  make clean          - Remove all build artifacts"
	@echo "  make help           - Show this help"
