/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	init_simulation(t_data *data)
{
	data->stopped = 0;
	data->started = 0;
	data->start_time = 0;
	if (pthread_mutex_init(&data->state_mutex, NULL) != 0)
		return (1);
	if (pthread_mutex_init(&data->log_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&data->state_mutex);
		return (1);
	}
	if (pthread_cond_init(&data->start_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&data->log_mutex);
		pthread_mutex_destroy(&data->state_mutex);
		return (1);
	}
	return (0);
}

void	cleanup_simulation(t_data *data)
{
	pthread_cond_destroy(&data->start_cond);
	pthread_mutex_destroy(&data->log_mutex);
	pthread_mutex_destroy(&data->state_mutex);
}

int	simulation_stopped(t_data *data)
{
	int	stopped;

	pthread_mutex_lock(&data->state_mutex);
	stopped = data->stopped;
	pthread_mutex_unlock(&data->state_mutex);
	return (stopped);
}

void	stop_simulation(t_data *data)
{
	pthread_mutex_lock(&data->scheduler_mutex);
	pthread_mutex_lock(&data->state_mutex);
	data->stopped = 1;
	pthread_cond_broadcast(&data->start_cond);
	pthread_mutex_unlock(&data->state_mutex);
	pthread_cond_broadcast(&data->scheduler_cond);
	pthread_mutex_unlock(&data->scheduler_mutex);
}

void	set_start_time(t_data *data)
{
	int		i;
	long	start;

	pthread_mutex_lock(&data->scheduler_mutex);
	pthread_mutex_lock(&data->state_mutex);
	start = get_time_ms();
	data->start_time = start;
	i = 0;
	while (i < data->number_of_coders)
	{
		data->coders[i].last_compile_start = start;
		i++;
	}
	prepare_initial_requests(data);
	data->started = 1;
	pthread_cond_broadcast(&data->start_cond);
	pthread_mutex_unlock(&data->state_mutex);
	pthread_mutex_unlock(&data->scheduler_mutex);
}
