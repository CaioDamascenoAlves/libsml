# Makefile for VME Tests

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2
INCLUDES = -I../../include -I../include
LDFLAGS = -lm
VULKAN_FLAGS = -lvulkan

# Source files
CONNECTIVITY_SRC = ../src/vme_connectivity.c
SWAR_PARSER_SRC = ../src/vme_swar_parser.c
VME_CORE_SRC = ../src/vme_core.c
VME_DISPATCH_SRC = ../src/vme_dispatch.c
VME_PROPS_SRC = ../src/vme_properties.c

TEST_CONNECTIVITY = test_connectivity.c
TEST_MULTI_DISPATCH = test_multi_dispatch.c

BENCH_VME_PARSER = benchmark_vme_parser.c
BENCH_SWAR = benchmark_swar_parser.c
BENCH_CHEMBL = benchmark_chembl_real.c
BENCH_CHEMBL_OMP = benchmark_chembl_omp.c
BENCH_CHEMBL_GPU_MULTI = benchmark_chembl_gpu_multi.c
VERIFY_CORRECTNESS = verify_correctness_chembl.c
VALIDATE_CHEMBL = validate_chembl.c

all: test_connectivity test_swar_parser benchmark_char_classification test_vme_parser benchmark_vme_parser validate_chembl benchmark_swar_parser benchmark_chembl_real benchmark_chembl_omp verify_correctness_chembl test_multi_dispatch test_bitscan

test_connectivity: $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_connectivity $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

verify_correctness_chembl: $(VERIFY_CORRECTNESS) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o verify_correctness_chembl $(VERIFY_CORRECTNESS) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

test_bitscan: test_bitscan.c $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_bitscan test_bitscan.c $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

benchmark_swar_parser: $(BENCH_SWAR) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o benchmark_swar_parser $(BENCH_SWAR) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

benchmark_chembl_real: $(BENCH_CHEMBL) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o benchmark_chembl_real $(BENCH_CHEMBL) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

benchmark_chembl_omp: $(BENCH_CHEMBL_OMP) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) -fopenmp $(INCLUDES) -o benchmark_chembl_omp $(BENCH_CHEMBL_OMP) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

test_swar_parser: $(TEST_SWAR) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_swar_parser $(TEST_SWAR) $(SWAR_PARSER_SRC) $(LDFLAGS)

benchmark_char_classification: $(BENCH_CHAR) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o benchmark_char_classification $(BENCH_CHAR) $(SWAR_PARSER_SRC) $(LDFLAGS)

test_vme_parser: $(TEST_VME_PARSER) $(VME_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_vme_parser $(TEST_VME_PARSER) $(VME_PARSER_SRC) $(LDFLAGS)

benchmark_vme_parser: $(BENCH_VME_PARSER) $(VME_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o benchmark_vme_parser $(BENCH_VME_PARSER) $(VME_PARSER_SRC) $(LDFLAGS)

validate_chembl: $(VALIDATE_CHEMBL) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o validate_chembl $(VALIDATE_CHEMBL) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

test_multi_dispatch: $(TEST_MULTI_DISPATCH) $(VME_CORE_SRC) $(VME_DISPATCH_SRC) $(VME_PROPS_SRC) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_multi_dispatch $(TEST_MULTI_DISPATCH) $(VME_CORE_SRC) $(VME_DISPATCH_SRC) $(VME_PROPS_SRC) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

benchmark_chembl_gpu_multi: $(BENCH_CHEMBL_GPU_MULTI) $(VME_CORE_SRC) $(VME_DISPATCH_SRC) $(VME_PROPS_SRC) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) -fopenmp $(INCLUDES) -o benchmark_chembl_gpu_multi $(BENCH_CHEMBL_GPU_MULTI) $(VME_CORE_SRC) $(VME_DISPATCH_SRC) $(VME_PROPS_SRC) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

clean:
	rm -f test_connectivity test_swar_parser benchmark_char_classification test_vme_parser benchmark_vme_parser validate_chembl test_multi_dispatch benchmark_chembl_gpu_multi test_bitscan

run: test_connectivity
	./test_connectivity

run-swar: test_swar_parser
	./test_swar_parser

.PHONY: all clean run run-swar