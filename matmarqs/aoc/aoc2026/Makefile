CC := gcc
CFLAGS := -O0 -ggdb -Wall -Wextra -Werror -std=c99 -lm

.PHONY: usage clean

usage:
	@echo 'Usage: make <01.1-ids.out>'

%.out: %.c utils.h
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f *.out *\~
