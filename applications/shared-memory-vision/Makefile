CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
all: bin/master bin/processA bin/processB

bin:
	mkdir -p bin

bin/master: src/master.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm -lrt

bin/processA: src/processA.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lbmp -lncurses -lm -lrt

bin/processB: src/processB.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lbmp -lncurses -lm -lrt

clean:
	rm -rf bin
.PHONY: all clean
