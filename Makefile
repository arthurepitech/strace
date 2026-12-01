##
## EPITECH PROJECT, 2024
## strace
## File description:
## Builds strace, runs the tests, builds the web demo
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -O2
CPPFLAGS	+=	-D_GNU_SOURCE -Iinclude

include sources.mk

# The mandatory strace: x86-64 programs, constants printed as numbers. The
# bonus build, with their names and 32-bit programs, is in bonus/.
SRC			=	$(CORE)						\
				src/abi.c					\
				src/constants.c				\
				src/regs_x86_64.c

NAME		=	strace
UNIT_TESTS	=	unit_tests
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all -g

all: $(NAME)

$(NAME): $(SRC) src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

$(UNIT_TESTS): $(SRC) $(wildcard tests/unit/*.c)
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

unit: $(UNIT_TESTS)
	./$(UNIT_TESTS)

fixtures:
	$(MAKE) -C tests/fixtures

golden: all fixtures
	sh tests/run_golden.sh ./$(NAME)

# strace prints its constants as numbers with -X raw, as this one does.
compare: all fixtures
	python3 tests/compare_strace.py ./$(NAME) --raw-constants

# AddressSanitizer sets the core size limit to 0, which the traced programs
# would inherit: they would no longer end with "(core dumped)".
sanitized: export ASAN_OPTIONS = disable_coredump=0
sanitized: fixtures
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o strace_sanitized $(SRC) src/main.c
	sh tests/run_golden.sh ./strace_sanitized
	python3 tests/compare_strace.py ./strace_sanitized --raw-constants

# Lines and branches run by the tests of both builds, the bonus one included.
coverage: fixtures unit
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o strace_coverage $(SRC) src/main.c
	sh tests/run_golden.sh ./strace_coverage > /dev/null
	python3 tests/compare_strace.py ./strace_coverage --raw-constants > /dev/null
	$(MAKE) -C bonus coverage
	gcovr --exclude tests/ --exclude bonus/tests/ --exclude src/syscall_table.c \
		--exclude src/errnos.c --exclude bonus/src/syscall_table_i386.c \
		--fail-under-line 80 --fail-under-branch 80 --print-summary --txt coverage.txt

# The subject's rules, checked on both builds: the Makefile rules, the
# libraries and functions they import, and the ptrace requests and programs
# the real strace sees (functions.json). It rebuilds them from scratch.
subject:
	python3 ci/check_subject.py functions.json

bonus:
	$(MAKE) -C bonus

tests_run: unit golden compare sanitized
	$(MAKE) -C bonus tests_run
	$(MAKE) subject

web:
	$(MAKE) -C web

clean:
	rm -f *.gcda *.gcno
	$(MAKE) -C tests/fixtures clean
	$(MAKE) -C bonus clean

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS) strace_sanitized strace_coverage coverage.txt functions.json
	$(MAKE) -C bonus fclean

re: fclean all

.PHONY: all unit fixtures golden compare sanitized coverage subject bonus tests_run web clean fclean re
