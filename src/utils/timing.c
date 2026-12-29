/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   timing.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time_us(void)
{
	struct timespec	ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return (-1);
	return (ts.tv_sec * 1000000L + ts.tv_nsec / 1000L);
}

long	get_time_ms(void)
{
	long	now;

	now = get_time_us();
	if (now < 0)
		return (-1);
	return (now / 1000);
}

int	simulation_sleep_until(t_data *data, long deadline)
{
	long	remaining;
	long	delay;

	while (!simulation_stopped(data))
	{
		remaining = deadline - get_time_us();
		if (remaining < 0)
			return (0);
		if (remaining > 100)
		{
			delay = remaining / 2;
			if (delay > 1000)
				delay = 1000;
			usleep(delay);
		}
	}
	return (1);
}

int	update_compile_time(t_data *data, t_coder *coder, long *start)
{
	long	now;

	pthread_mutex_lock(&data->state_mutex);
	*start = get_time_us();
	now = *start / 1000;
	if (data->stopped || now - coder->last_compile_start
		>= data->time_to_burnout)
	{
		pthread_mutex_unlock(&data->state_mutex);
		return (1);
	}
	coder->last_compile_start = now;
	pthread_mutex_unlock(&data->state_mutex);
	return (0);
}
