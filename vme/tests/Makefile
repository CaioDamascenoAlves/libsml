# Makefile for VME Tests

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2
INCLUDES = -I../../include -I../include
LDFLAGS = -lm

# Source files
CONNECTIVITY_SRC = ../src/vme_connectivity.c
SWAR_PARSER_SRC = ../src/vme_swar_parser.c

TEST_CONNECTIVITY = test_connectivity.c

BENCH_VME_PARSER = benchmark_vme_parser.c
BENCH_SWAR = benchmark_swar_parser.c
BENCH_CHEMBL = benchmark_chembl_real.c
BENCH_CHEMBL_OMP = benchmark_chembl_omp.c
VALIDATE_CHEMBL = validate_chembl.c

all: test_connectivity test_swar_parser benchmark_char_classification test_vme_parser benchmark_vme_parser validate_chembl benchmark_swar_parser benchmark_chembl_real benchmark_chembl_omp

test_connectivity: $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_connectivity $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC) $(SWAR_PARSER_SRC) $(LDFLAGS)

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

clean:
	rm -f test_connectivity test_swar_parser benchmark_char_classification test_vme_parser benchmark_vme_parser validate_chembl

run: test_connectivity
	./test_connectivity

run-swar: test_swar_parser
	./test_swar_parser

.PHONY: all clean run run-swar
