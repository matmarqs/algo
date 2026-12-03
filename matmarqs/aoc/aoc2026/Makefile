CC := gcc
CFLAGS := -O0 -ggdb -Wall -Wextra -std=c99

.PHONY: all clean

all: 01.1-ids.out 01.2-ids.out

%.out: %.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm *.out
