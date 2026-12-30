/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:10:56 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	wait_for_start(t_data *data)
{
	int	stopped;

	pthread_mutex_lock(&data->mutex);
	while (!data->started && !data->stopped)
		pthread_cond_wait(&data->cond, &data->mutex);
	stopped = data->stopped;
	pthread_mutex_unlock(&data->mutex);
	return (stopped);
}

int	is_stopped(t_data *data)
{
	int	stopped;

	pthread_mutex_lock(&data->mutex);
	stopped = data->stopped;
	pthread_mutex_unlock(&data->mutex);
	return (stopped);
}

static int	all_finished(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->num_coders)
	{
		if (data->coders[i].compiles_done < data->compiles_required)
			return (0);
		i++;
	}
	return (1);
}

static int	check_burnout(t_data *data)
{
	int		i;
	long	now;
	long	limit;

	now = get_time_us();
	limit = (long)data->time_to_burnout * 1000;
	i = 0;
	while (i < data->num_coders)
	{
		if (now - data->coders[i].last_compile_us >= limit)
		{
			data->stopped = 1;
			print_log(data, data->coders[i].id, "burned out", now);
			return (1);
		}
		i++;
	}
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_data	*data;

	data = (t_data *)arg;
	if (wait_for_start(data))
		return (NULL);
	while (1)
	{
		pthread_mutex_lock(&data->mutex);
		if (data->stopped || all_finished(data) || check_burnout(data))
		{
			data->stopped = 1;
			pthread_cond_broadcast(&data->cond);
			pthread_mutex_unlock(&data->mutex);
			return (NULL);
		}
		pthread_mutex_unlock(&data->mutex);
		usleep(500);
	}
	return (NULL);
}
