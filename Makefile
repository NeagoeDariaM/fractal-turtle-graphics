CC=gcc
CFLAGS=-Wall -Wextra -std=c99
LDFLAGS = -lm

TARGETS=runic

build: $(TARGETS)

runic: runic.c
	$(CC) $(CFLAGS) runic.c -o runic $(LDFLAGS)

clean:
	rm -f $(TARGETS)

.PHONY: pack clean
