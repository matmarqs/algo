CC := gcc
CFLAGS := -O0 -ggdb -Wall -Wextra -Werror -std=c99
CPPFLAGS := -MD -MP
LDFLAGS := -lm

MAKEFLAGS += -j$(shell nproc)

.PHONY: all clean

C_FILES := $(shell find . -type f -name '*.c')
OUT_FILES := $(C_FILES:%.c=%.out)
DEPS := $(OUT_FILES:.out=.d)

all: $(OUT_FILES)

%.out: %.c utils.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< -o $@

clean:
	rm -f *.out *\~ *.d

-include $(DEPS)
