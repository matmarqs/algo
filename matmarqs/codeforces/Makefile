CC := gcc
CFLAGS := -O0 -ggdb -Wall -Wextra -Werror -std=c11 -pedantic
CPPFLAGS := -MD -MP
LDFLAGS := -lm

MAKEFLAGS += -j$(shell nproc)

.PHONY: default clean

# C_FILES := $(shell find . -type f -name '*.c')
# OUT_FILES := $(C_FILES:%.c=%.out)
# DEPS := $(OUT_FILES:.out=.d)

default:
	@echo "Usage: make <1593c-save_more_mice.out>"

%.out: %.c
	inline.py $< > solution.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) solution.c -o $@

clean:
	rm -f *.out *\~ *.d solution.c

-include $(DEPS)
