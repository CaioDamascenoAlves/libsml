# Makefile for VME Tests

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2
INCLUDES = -I../../include -I../include
LDFLAGS = -lm

# Source files
CONNECTIVITY_SRC = ../src/vme_connectivity.c
TEST_CONNECTIVITY = test_connectivity.c

SWAR_PARSER_SRC = ../src/vme_swar_parser.c
TEST_SWAR = test_swar_parser.c
BENCH_CHAR = benchmark_char_classification.c
VME_PARSER_SRC = ../src/vme_parser.c
TEST_VME_PARSER = test_vme_parser.c

all: test_connectivity test_swar_parser benchmark_char_classification test_vme_parser

test_connectivity: $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_connectivity $(TEST_CONNECTIVITY) $(CONNECTIVITY_SRC) $(LDFLAGS)

test_swar_parser: $(TEST_SWAR) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_swar_parser $(TEST_SWAR) $(SWAR_PARSER_SRC) $(LDFLAGS)

benchmark_char_classification: $(BENCH_CHAR) $(SWAR_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o benchmark_char_classification $(BENCH_CHAR) $(SWAR_PARSER_SRC) $(LDFLAGS)

test_vme_parser: $(TEST_VME_PARSER) $(VME_PARSER_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_vme_parser $(TEST_VME_PARSER) $(VME_PARSER_SRC) $(LDFLAGS)

clean:
	rm -f test_connectivity test_swar_parser benchmark_char_classification test_vme_parser

run: test_connectivity
	./test_connectivity

run-swar: test_swar_parser
	./test_swar_parser

.PHONY: all clean run run-swar
