/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Spread odd-ring initial starts across one compile + cooldown cycle. */
static void	enqueue_group(t_data *data, int i)
{
	long	slots;
	long	spacing;
	long	offset;
	long	deadline;

	slots = data->num_coders / 2;
	spacing = ((long)data->time_to_compile + data->dongle_cooldown) * 1000;
	deadline = data->start_time_us + (long)data->time_to_burnout * 1000;
	while (i < data->num_coders)
	{
		offset = 0;
		if (data->num_coders % 2 == 1)
			offset = (data->next_sequence * spacing + slots - 1) / slots;
		data->coders[i].ready_at_us = data->start_time_us + offset;
		queue_request(&data->coders[i], deadline);
		if (data->num_coders - i <= 2)
			break ;
		i += 2;
	}
}

void	prepare_initial_requests(t_data *data)
{
	if (data->num_coders < 2)
		return ;
	enqueue_group(data, 0);
	enqueue_group(data, 1);
}

static int	dongles_busy(t_coder *coder)
{
	int	busy;

	pthread_mutex_lock(&coder->left->mutex);
	busy = coder->left->in_use;
	pthread_mutex_unlock(&coder->left->mutex);
	if (busy)
		return (1);
	pthread_mutex_lock(&coder->right->mutex);
	busy = coder->right->in_use;
	pthread_mutex_unlock(&coder->right->mutex);
	return (busy);
}

static void	wait_for_dongles(t_coder *coder)
{
	struct timespec	ts;

	if (dongles_busy(coder))
	{
		pthread_cond_wait(&coder->data->cond, &coder->data->mutex);
		return ;
	}
	clock_gettime(CLOCK_REALTIME, &ts);
	ts.tv_nsec += 1000000L;
	if (ts.tv_nsec >= 1000000000L)
	{
		ts.tv_sec++;
		ts.tv_nsec -= 1000000000L;
	}
	pthread_cond_timedwait(&coder->data->cond, &coder->data->mutex, &ts);
}

int	acquire_dongles(t_coder *coder, long *start_us)
{
	t_data	*data;
	long	now;

	data = coder->data;
	pthread_mutex_lock(&data->mutex);
	if (!data->stopped && !coder->queued)
		queue_request(coder, coder->last_compile_us
			+ (long)data->time_to_burnout * 1000);
	while (!data->stopped)
	{
		now = get_time_us();
		if (can_take_dongles(coder, now) && now - coder->last_compile_us
			< (long)data->time_to_burnout * 1000)
		{
			take_dongles(coder, now);
			*start_us = now;
			print_compile(data, coder->id, now);
			pthread_mutex_unlock(&data->mutex);
			return (0);
		}
		wait_for_dongles(coder);
	}
	pthread_mutex_unlock(&data->mutex);
	return (1);
}
