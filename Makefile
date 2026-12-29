NAME		= codexion

RM 			= rm -f
CC			= cc
CFLAGS		= -Wall -Wextra -Werror -pthread
INCLUDES	= -Iinclude

SRCS		=	src/main.c \
				src/parsing.c \
				src/simulation/init.c \
				src/simulation/simulation.c \
				src/simulation/threads.c \
				src/simulation/monitor.c \
				src/simulation/start_barrier.c \
				src/coders/coder.c \
				src/coders/coders.c \
				src/dongles/dongle.c \
				src/dongles/dongle_access.c \
				src/heap/heap.c \
				src/heap/heap_utils.c \
				src/heap/heap_remove.c \
				src/scheduler/scheduler.c \
				src/scheduler/scheduler_request.c \
				src/scheduler/scheduler_priority.c \
				src/scheduler/scheduler_wait.c \
				src/scheduler/scheduler_start.c \
				src/utils/timing.c \
				src/utils/log.c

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
