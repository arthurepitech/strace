##
## EPITECH PROJECT, 2024
## strace
## File description:
## The bonus build: flags by name and 32-bit (i386) programs
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -O2
CPPFLAGS	+=	-D_GNU_SOURCE -I../include -Iinclude -I../tests/unit

include ../sources.mk

# The registers are those of x86-64, or of i386 when strace is built for i386.
ifeq ($(shell echo __x86_64__ | $(CC) -E -P -x c - 2>/dev/null | tr -d ' '),1)
REGS		=	../src/regs_x86_64.c
else
REGS		=	src/regs_i386.c
endif

SRC			=	$(addprefix ../,$(CORE))	\
				$(REGS)						\
				src/abi.c					\
				src/constants_files.c		\
				src/constants_process.c		\
				src/constants_termios.c		\
				src/syscall_table_i386.c	\
				src/xlat.c

# The unit tests of ../tests/unit that hold for both builds, and these.
SHARED_TESTS =	../tests/unit/test_edges.c		\
				../tests/unit/test_format.c		\
				../tests/unit/test_options.c	\
				../tests/unit/test_printer.c	\
				../tests/unit/test_process.c	\
				../tests/unit/test_syscall_table.c

NAME		=	strace
UNIT_TESTS	=	unit_tests
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all -g

all: $(NAME)

$(NAME): $(SRC) ../src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

$(UNIT_TESTS): $(SRC) $(SHARED_TESTS) $(wildcard tests/unit/*.c)
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

fixtures:
	$(MAKE) -C ../tests/fixtures

golden: all fixtures
	sh ../tests/run_golden.sh ./$(NAME) tests/golden

compare: all fixtures
	python3 ../tests/compare_strace.py ./$(NAME) --cases tests/cases.txt

sanitized: export ASAN_OPTIONS = disable_coredump=0
sanitized: fixtures
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o strace_sanitized $(SRC) ../src/main.c
	sh ../tests/run_golden.sh ./strace_sanitized tests/golden
	python3 ../tests/compare_strace.py ./strace_sanitized --cases tests/cases.txt

# Run by the coverage rule of ../Makefile, which reports both builds together.
coverage: fixtures unit
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o strace_coverage $(SRC) ../src/main.c
	sh ../tests/run_golden.sh ./strace_coverage tests/golden > /dev/null
	python3 ../tests/compare_strace.py ./strace_coverage --cases tests/cases.txt > /dev/null

tests_run: unit golden compare sanitized

clean:
	rm -f *.gcda *.gcno

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS) strace_sanitized strace_coverage

re: fclean all

.PHONY: all unit fixtures golden compare sanitized coverage tests_run clean fclean re
