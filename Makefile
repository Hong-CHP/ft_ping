NAME = ft_ping

# compiler flags
CC = gcc
INCLUDES = -I includes
CFLAGS = -Wall -Wextra -Werror $(INCLUDES)

# directory
SRC_DIR = src
OBJ_DIR = obj

SRCS = $(SRC_DIR)/ft_ping.c \
		$(SRC_DIR)/parsing.c \
		$(SRC_DIR)/init.c \
		$(SRC_DIR)/build_icmp.c \
		$(SRC_DIR)/print_statistics.c \

OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME) -lm

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c includes/ft_ping.h | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re