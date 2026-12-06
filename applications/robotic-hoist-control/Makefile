CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -std=gnu11
all: bin/master bin/command bin/inspection bin/motorx bin/motorz bin/estimator bin/watchdog

bin:
	mkdir -p bin

bin/master: src/master.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm

bin/command: src/command_console.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lncurses -lm

bin/inspection: src/inspection_console.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lncurses -lm

bin/motorx: src/motorx.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm

bin/motorz: src/motorz.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm

bin/estimator: src/estimator.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm

bin/watchdog: src/watchdog.c $(wildcard src/*.h include/*.h) | bin
	$(CC) $(CFLAGS) $< -o $@ -lm

clean:
	rm -rf bin
.PHONY: all clean
