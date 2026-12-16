CC ?= cc
CFLAGS ?= -O2 -std=c17 -Wall -Wextra

all: dse_bench

dse_bench: dse_bench.c
	$(CC) $(CFLAGS) dse_bench.c -o dse_bench

test: dse_bench
	./dse_bench

clean:
	rm -f dse_bench dse_bench.exe dse_bench.obj

.PHONY: all test clean
