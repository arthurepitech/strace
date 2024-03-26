##
## EPITECH PROJECT, 2024
## strace
## File description:
## Makefile
##

NAME		=	strace
TEST_NAME	=	unit_tests

MAIN 		=	src/main.c

SRC			=	src/check_arguments.c 		\
				src/detect_architecture.c	\
				src/display_trace.c			\

OBJ			=	$(SRC:.c=.o)	\
				$(MAIN:.c=.o)	\

COV_DIR		=	tests/gcovr
TEST_FLAGS	=	-Wall -Wextra --coverage -lcriterion -I./include
GCOVR_FLAGS	=	--exclude tests/ --sort-uncovered --print-summary

all: 	$(NAME)

$(NAME): $(OBJ)
	cc -o $(NAME) $(OBJ) -I./include

%.o: %.c
	cc -g3 -W -Wall -Wextra -o $@ -c $<

clean:
	rm -rf *.dSYM
	rm -f *.gcda
	rm -f *.gcno
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)
	rm -f $(TEST_NAME)
	rm -rf $(COV_DIR)

re: fclean all clean

tests_run:
	make clean
	cc -o $(TEST_NAME) $(SRC) $(TEST_SRC) $(TEST_FLAGS)
	./$(TEST_NAME)

gcovr: tests_run
	rm -rf $(COV_DIR)/coverage.*
	mkdir -p $(COV_DIR)
	gcovr $(GCOVR_FLAGS) --html --html-details -o $(COV_DIR)/coverage.html
	make clean

.PHONY: all clean fclean re
