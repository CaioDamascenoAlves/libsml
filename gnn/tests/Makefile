CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -march=native -mavx2 -mpopcnt
INCLUDES = -I../include
LDFLAGS = -lm

SRC = ../src/ternary_matmul.c

all: test_ternary bench_ternary

test_ternary: test_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o test_ternary test_ternary.c $(SRC) $(LDFLAGS)

bench_ternary: bench_ternary.c $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o bench_ternary bench_ternary.c $(SRC) $(LDFLAGS)

clean:
	rm -f test_ternary bench_ternary

run: test_ternary
	./test_ternary

.PHONY: all clean run
