/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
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

int	is_stopped(t_data *data)
{
	int	stopped;

	pthread_mutex_lock(&data->mutex);
	stopped = data->stopped;
	pthread_mutex_unlock(&data->mutex);
	return (stopped);
}

int	sleep_until(t_data *data, long target_us)
{
	long	rem;

	while (!is_stopped(data))
	{
		rem = target_us - get_time_us();
		if (rem <= 0)
			return (0);
		if (rem > 2000)
			usleep(1000);
		else if (rem > 100)
			usleep(rem / 2);
		else
		{
			while (get_time_us() < target_us)
				;
			return (0);
		}
	}
	return (1);
}

void	print_log(t_data *data, int id, const char *msg, long now_us)
{
	long	ms;

	ms = (now_us - data->start_time_us) / 1000;
	if (printf("%ld %d %s\n", ms, id, msg) < 0 || fflush(stdout) != 0)
		data->stopped = 1;
}

void	print_compile(t_data *data, int id, long now_us)
{
	long	ms;

	ms = (now_us - data->start_time_us) / 1000;
	if (printf("%ld %d has taken a dongle\n%ld %d has taken a dongle\n"
			"%ld %d is compiling\n", ms, id, ms, id, ms, id) < 0
		|| fflush(stdout) != 0)
		data->stopped = 1;
}
