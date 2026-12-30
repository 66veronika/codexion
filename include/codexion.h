/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 19:16:07 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <limits.h>
# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <time.h>
# include <unistd.h>

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef struct s_data	t_data;
typedef struct s_coder	t_coder;

typedef struct s_request
{
	t_coder	*coder;
	long	deadline_us;
	long	sequence;
}	t_request;

typedef struct s_heap
{
	t_request	*items[2];
	int			size;
}	t_heap;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	long			available_at_us;
	int				in_use;
	t_heap			heap;
}	t_dongle;

struct s_coder
{
	int			id;
	int			compiles_done;
	int			queued;
	long		ready_at_us;
	long		last_compile_us;
	pthread_t	thread;
	t_data		*data;
	t_dongle	*left;
	t_dongle	*right;
	t_request	request;
};

struct s_data
{
	int				num_coders;
	int				time_to_burnout;
	int				time_to_compile;
	int				time_to_debug;
	int				time_to_refactor;
	int				compiles_required;
	int				dongle_cooldown;
	t_scheduler		scheduler;
	t_coder			*coders;
	t_dongle		*dongles;
	long			start_time_us;
	long			next_sequence;
	int				started;
	int				stopped;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	pthread_t		monitor;
};

int			parse_args(int argc, char **argv, t_data *data);
int			init_data(t_data *data);
void		cleanup_data(t_data *data);

int			has_priority(t_data *data, t_request *a, t_request *b);
int			heap_push(t_data *data, t_heap *heap, t_request *req);
t_request	*heap_peek(t_heap *heap);
void		heap_pop(t_heap *heap);

int			can_take_dongles(t_coder *coder, long now_us);
int			queue_request(t_coder *coder, long deadline_us);
void		take_dongles(t_coder *coder, long now_us);
void		release_dongles(t_coder *coder);

void		prepare_initial_requests(t_data *data);
int			acquire_dongles(t_coder *coder, long *start_us);

void		*coder_routine(void *arg);
void		*monitor_routine(void *arg);
int			wait_for_start(t_data *data);

long		get_time_us(void);
int			is_stopped(t_data *data);
int			sleep_until(t_data *data, long target_us);
void		print_log(t_data *data, int id, const char *msg, long now_us);
void		print_compile(t_data *data, int id, long now_us);

#endif
