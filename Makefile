# Variables
CC     = gcc
CFLAGS = -Wall -Wextra -g -std=c17
LIBS   = -lreadline
NAME   = aksh

# Source files
SRCS = src/main.c src/lexer.c src/parser.c src/executor.c \
		src/builtins.c src/expand.c src/signals.c src/ai.c

# Object files
OBJS = $(SRCS:.c=.o)

# Rules

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) $(LIBS) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re