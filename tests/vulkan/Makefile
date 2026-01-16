# Makefile for Vulkan Tests
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I../../vme/include
LDFLAGS = -lvulkan -lm

TARGETS = test_vme_init test_vme_buffer test_vme_compute test_vme_logp test_vme_bridge

all: $(TARGETS)

test_vme_init: test_vme_init.c ../../vme/src/vme_core.c
	$(CC) $(CFLAGS) -o $@ test_vme_init.c ../../vme/src/vme_core.c $(LDFLAGS)

test_vme_buffer: test_vme_buffer.c ../../vme/src/vme_core.c
	$(CC) $(CFLAGS) -o $@ test_vme_buffer.c ../../vme/src/vme_core.c $(LDFLAGS)

test_vme_compute: test_vme_compute.c ../../vme/src/vme_core.c
	$(CC) $(CFLAGS) -o $@ test_vme_compute.c ../../vme/src/vme_core.c $(LDFLAGS)

test_vme_logp: test_vme_logp.c ../../vme/src/vme_core.c
	$(CC) $(CFLAGS) -o $@ test_vme_logp.c ../../vme/src/vme_core.c $(LDFLAGS)

test_vme_bridge: test_vme_bridge.c ../../vme/src/vme_bridge.c
	$(CC) $(CFLAGS) -o $@ test_vme_bridge.c ../../vme/src/vme_bridge.c $(LDFLAGS)

clean:
	rm -f $(TARGETS)
