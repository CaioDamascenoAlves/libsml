CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2 -mpopcnt
INCLUDES = -I../include
LDFLAGS = -lm

SRC = ../src/ternary_matmul.c

VME_SRC = ../../vme/src/vme_core.c ../../vme/src/vme_gnn.c
VME_INCLUDES = -I../../vme/include
VULKAN_FLAGS = -lvulkan

all: test_ternary bench_ternary test_gnn_message_pass

test_ternary: test_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_ternary test_ternary.c $(SRC) $(LDFLAGS)

bench_ternary: bench_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o bench_ternary bench_ternary.c $(SRC) $(LDFLAGS)

test_gnn_message_pass: test_gnn_message_pass.c $(VME_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(VME_INCLUDES) -o test_gnn_message_pass test_gnn_message_pass.c $(VME_SRC) $(LDFLAGS) $(VULKAN_FLAGS)

clean:
	rm -f test_ternary bench_ternary test_gnn_message_pass

run: test_ternary
	./test_ternary

.PHONY: all clean run
