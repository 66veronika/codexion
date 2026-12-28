/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_request.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	submit_request(t_coder *coder)
{
	t_data		*data;
	t_request	request;

	data = coder->data;
	request.coder = coder;
	request.sequence = data->next_sequence++;
	pthread_mutex_lock(&data->state_mutex);
	request.deadline = coder->last_compile_start
		+ data->time_to_burnout;
	pthread_mutex_unlock(&data->state_mutex);
	return (heap_push(data, request));
}

static int	is_coder_turn(t_coder *coder)
{
	t_data	*data;
	int		i;

	data = coder->data;
	i = heap_find(data, coder);
	if (i == -1)
		return (0);
	if (!initial_request_ready(data, &data->heap.requests[i]))
		return (0);
	if (!can_acquire_dongles(coder))
		return (0);
	if (has_conflicting_priority(data, &data->heap.requests[i]))
		return (0);
	return (1);
}

static void	grant_request(t_coder *coder)
{
	t_data	*data;

	data = coder->data;
	heap_remove(data, heap_find(data, coder));
	reserve_dongles(coder);
	pthread_cond_broadcast(&data->scheduler_cond);
}

int	acquire_dongles(t_coder *coder)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->scheduler_mutex);
	if (simulation_stopped(data)
		|| (heap_find(data, coder) == -1 && submit_request(coder) != 0))
	{
		pthread_mutex_unlock(&data->scheduler_mutex);
		return (1);
	}
	pthread_cond_broadcast(&data->scheduler_cond);
	while (!simulation_stopped(data))
	{
		if (is_coder_turn(coder))
		{
			grant_request(coder);
			pthread_mutex_unlock(&data->scheduler_mutex);
			return (0);
		}
		wait_for_turn(coder);
	}
	pthread_mutex_unlock(&data->scheduler_mutex);
	return (1);
}
