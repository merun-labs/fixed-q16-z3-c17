CC ?= cc
CFLAGS ?= -O2 -std=c17 -Wall -Wextra
PYTHON ?= python3

all: q16_bench

q16_bench: q16_bench.c
	$(CC) $(CFLAGS) q16_bench.c -o q16_bench

test: q16_bench
	./q16_bench

prove:
	$(PYTHON) verify_q16_z3.py

clean:
	rm -f q16_bench q16_bench.exe q16_bench.obj

.PHONY: all test prove clean
