NAME		= codexion

RM 			= rm -rf
CC			= cc
CFLAGS		= -Wall -Wextra -Werror -pthread
INCLUDES	= -Iinclude

SRCS		=	src/main.c\
				src/parsing.c\
				src/coders.c\
				src/dongle.c \
				src/simulation.c \
				src/monitor.c \
				src/coder.c \
				src/threads.c \
				src/log.c \
				src/heap.c \
				src/scheduler.c \
				src/heap_utils.c \
				src/init.c \
				src/dongle_access.c \
				src/scheduler_request.c \
				src/timing.c \
				src/start_barrier.c \
				src/heap_remove.c \
				src/scheduler_priority.c \
				src/scheduler_wait.c \
				src/scheduler_start.c



OBJS 		= $(SRCS:.c=.o)
HEADERS 	= include/codexion.h

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(NAME)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) $(OBJS)

fclean: clean
	$(RM) $(NAME)

re: fclean
	$(MAKE) all

.PHONY: all clean fclean re
