##
## EPITECH PROJECT, 2024
## strace
## File description:
## Builds the programs the tests trace, for x86-64 and for i386
##

CC			?=	cc
CFLAGS		=	-O1 -g0 -fno-stack-protector -Wall -Wextra

PROGRAMS	=	hello files signals segfault exit_code fork_wait strings \
				sleeper interrupted abort
BIN			=	bin

all: $(PROGRAMS:%=$(BIN)/%) $(PROGRAMS:%=$(BIN)/%_static) $(BIN)/nolibc \
	$(BIN)/hello32_static

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: src/%.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $<

$(BIN)/%_static: src/%.c | $(BIN)
	$(CC) $(CFLAGS) -static -o $@ $<

# Committed, never rebuilt: the golden traces depend on its exact bytes.
# Remove it to build it again from src/nolibc.c.
$(BIN)/nolibc: | $(BIN)
	$(CC) $(CFLAGS) -static -no-pie -nostdlib -o $@ src/nolibc.c


$(BIN)/hello32_static: src/hello.c | $(BIN)
	$(CC) $(CFLAGS) -m32 -static -o $@ $<

clean:
	find $(BIN) -type f ! -name nolibc -delete 2>/dev/null || true

.PHONY: all clean
