/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 19:16:07 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/26 21:54:48 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <sys/time.h>
# include <stdlib.h>
# include <unistd.h>
# include <stdio.h>
# include <string.h>
# include <limits.h>
# include <time.h>

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	long			available_at_us;
	int				in_use;
}	t_dongle;

typedef struct s_data	t_data;

typedef struct s_coder
{
	int			id;
	int			compiles_done;
	int			heap_index;
	long		last_compile_start;
	pthread_t	thread;
	t_data		*data;
	t_dongle	*left_dongle;
	t_dongle	*right_dongle;
}	t_coder;

typedef struct s_request
{
	t_coder	*coder;
	long	deadline;
	long	sequence;
}	t_request;

typedef struct s_heap
{
	t_request	*requests;
	int			size;
	int			capacity;
}	t_heap;

struct s_data
{
	int				number_of_coders;
	int				time_to_burnout;
	int				time_to_compile;
	int				time_to_debug;
	int				time_to_refactor;
	int				number_of_compiles_required;
	int				dongle_cooldown;
	t_scheduler		scheduler;
	t_coder			*coders;
	t_dongle		*dongles;
	long			start_time;
	int				stopped;
	pthread_mutex_t	state_mutex;
	pthread_mutex_t	log_mutex;
	t_heap			heap;
	long			next_sequence;
	pthread_mutex_t	scheduler_mutex;
	pthread_cond_t	scheduler_cond;
	pthread_t		monitor;
	int				started;
	pthread_cond_t	start_cond;
};

int		parse_arguments(int argc, char **argv, t_data *data);
int		init_coders(t_data *data);
int		init_dongles(t_data *data);
void	cleanup_dongles(t_data *data);
int		init_simulation(t_data *data);
int		simulation_stopped(t_data *data);
void	cleanup_simulation(t_data *data);
void	stop_simulation(t_data *data);
void	set_start_time(t_data *data);
long	get_time_ms(void);
void	*coder_routine(void *arg);
int		start_threads(t_data *data);
void	join_threads(t_data *data);
void	log_action(t_coder *coder, char *message);
void	log_compile(t_coder *coder);
void	assign_dongles(t_data *data);
int		init_heap(t_data *data);
void	cleanup_heap(t_data *data);
int		init_scheduler(t_data *data);
void	cleanup_scheduler(t_data *data);
int		request_has_priority(t_data *data, t_request *a, t_request *b);
void	heap_swap(t_request *a, t_request *b);
int		heap_push(t_data *data, t_request request);
void	heap_sift_down(t_data *data, int i);
int		init_all(t_data *data);
void	cleanup_all(t_data *data);
int		can_acquire_dongles(t_coder *coder);
void	reserve_dongles(t_coder *coder);
void	release_dongles(t_coder *coder);
int		acquire_dongles(t_coder *coder);
int		is_coder_turn(t_coder *coder);
int		simulation_sleep_until(t_data *data, long deadline);
void	*monitor_routine(void *arg);
int		update_compile_time(t_data *data, t_coder *coder, long *start);
int		wait_for_start(t_data *data);
int		heap_find(t_data *data, t_coder *coder);
void	heap_remove(t_data *data, int i);
int		has_conflicting_priority(t_data *data, t_request *request);
void	wait_for_turn(t_coder *coder);
void	prepare_initial_requests(t_data *data);
int		initial_request_ready(t_data *data, t_request *request);
long	initial_request_wait(t_data *data, t_request *request);

long	get_time_us(void);
void	set_dongle_state(t_dongle *dongle, int in_use, long available);
int		write_log(long timestamp, int id, char *message);

#endif
