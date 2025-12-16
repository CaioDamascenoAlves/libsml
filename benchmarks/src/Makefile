# Makefile for benchmarks
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O3 -march=native -I../../include
LDFLAGS = -lm

# Targets
TARGETS = benchmark_properties benchmark_memory

# Directories
RESULTS_DIR = ../results

all: $(TARGETS)

benchmark_properties: benchmark_properties.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

benchmark_memory: benchmark_memory.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Run benchmark and generate results
run: benchmark_properties
	@mkdir -p $(RESULTS_DIR)
	@echo "Running libsml benchmark..."
	./benchmark_properties ../datasets/benchmark_molecules.csv > $(RESULTS_DIR)/libsml_properties.csv
	@echo "✓ Results saved to $(RESULTS_DIR)/libsml_properties.csv"

# Run Python comparison
compare: run
	@echo "Running RDKit comparison..."
	cd ../tools && python3 benchmark_molecular_properties.py

# Full benchmark pipeline
benchmark: compare
	@echo ""
	@echo "======================================"
	@echo "Benchmark Complete!"
	@echo "======================================"
	@echo "Results in: $(RESULTS_DIR)/"
	@ls -lh $(RESULTS_DIR)/

clean:
	rm -f $(TARGETS)
	rm -rf $(RESULTS_DIR)

.PHONY: all run compare benchmark clean
