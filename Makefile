NAME = codexion
CC = cc
CFLAGS = -Wall -Wextra -Werror -pthread -g

SRC_DIR = coders
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:.c=.o)
HEADERS = $(wildcard $(SRC_DIR)/*.h)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

test: $(NAME)
	SKIP_BUILD=1 bash tests/run_tests.sh

.PHONY: all clean fclean re test
