/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:10:56 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/26 17:14:05 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	all_coders_finished(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->number_of_coders)
	{
		if (data->coders[i].compiles_done
			< data->number_of_compiles_required)
			return (0);
		i++;
	}
	return (1);
}

static int	check_coders(t_data *data)
{
	int		i;
	long	now;

	if (all_coders_finished(data))
		return (1);
	i = 0;
	now = get_time_ms();
	while (i < data->number_of_coders)
	{
		if (now - data->coders[i].last_compile_start
			>= data->time_to_burnout)
		{
			data->stopped = 1;
			pthread_mutex_lock(&data->log_mutex);
			printf("%ld %d burned out\n",
				now - data->start_time, data->coders[i].id);
			pthread_mutex_unlock(&data->log_mutex);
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
		pthread_mutex_lock(&data->state_mutex);
		if (data->stopped || check_coders(data))
		{
			data->stopped = 1;
			pthread_mutex_unlock(&data->state_mutex);
			stop_simulation(data);
			return (NULL);
		}
		pthread_mutex_unlock(&data->state_mutex);
		usleep(500);
	}
	return (NULL);
}
