# Makefile for Vulkan Tests
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I../../vme/include
LDFLAGS = -lvulkan

test_vme_init: test_vme_init.c ../../vme/src/vme_core.c
	$(CC) $(CFLAGS) -o $@ test_vme_init.c ../../vme/src/vme_core.c $(LDFLAGS)

clean:
	rm -f test_vme_init
