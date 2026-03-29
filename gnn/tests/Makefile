CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2 -mpopcnt
INCLUDES = -I../include
LDFLAGS = -lm

SRC = ../src/ternary_matmul.c

VME_SRC = ../../vme/src/vme_core.c ../../vme/src/vme_gnn.c
VME_CONN_SRC = ../../vme/src/vme_connectivity.c ../../vme/src/vme_swar_parser.c
VME_INCLUDES = -I../../vme/include -I../../include
VULKAN_FLAGS = -lvulkan

all: test_ternary bench_ternary test_gnn_message_pass test_e2e_tox21 bench_e2e_tox21 bench_e2e_fast

test_ternary: test_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_ternary test_ternary.c $(SRC) $(LDFLAGS)

bench_ternary: bench_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o bench_ternary bench_ternary.c $(SRC) $(LDFLAGS)

test_gnn_message_pass: test_gnn_message_pass.c $(VME_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o test_gnn_message_pass test_gnn_message_pass.c $(VME_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

test_e2e_tox21: test_e2e_tox21.c $(SRC) $(VME_SRC) $(VME_CONN_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o test_e2e_tox21 test_e2e_tox21.c $(SRC) $(VME_SRC) $(VME_CONN_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

bench_e2e_tox21: bench_e2e_tox21.c $(SRC) $(VME_SRC) $(VME_CONN_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o bench_e2e_tox21 bench_e2e_tox21.c $(SRC) $(VME_SRC) $(VME_CONN_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

bench_e2e_fast: bench_e2e_fast.c $(SRC) $(VME_SRC) $(VME_CONN_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o bench_e2e_fast bench_e2e_fast.c $(SRC) $(VME_SRC) $(VME_CONN_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

clean:
	rm -f test_ternary bench_ternary test_gnn_message_pass test_e2e_tox21 bench_e2e_tox21 bench_e2e_fast

run: test_ternary
	./test_ternary

.PHONY: all clean run
