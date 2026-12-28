/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_wait.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	dongle_ready_at(t_dongle *dongle)
{
	long	ready;

	pthread_mutex_lock(&dongle->mutex);
	ready = dongle->available_at_us;
	if (dongle->in_use)
		ready = -1;
	pthread_mutex_unlock(&dongle->mutex);
	return (ready);
}

static long	get_cooldown_wait(t_coder *coder)
{
	long	left;
	long	right;
	long	now;

	left = dongle_ready_at(coder->left_dongle);
	right = dongle_ready_at(coder->right_dongle);
	if (left < 0 || right < 0)
		return (0);
	if (right > left)
		left = right;
	now = get_time_us();
	if (left > now)
		return (left - now);
	return (0);
}

static void	add_us(struct timespec *ts, long us)
{
	ts->tv_sec += us / 1000000;
	ts->tv_nsec += (us % 1000000) * 1000L;
	if (ts->tv_nsec >= 1000000000L)
	{
		ts->tv_sec++;
		ts->tv_nsec -= 1000000000L;
	}
}

void	wait_for_turn(t_coder *coder)
{
	t_data			*data;
	struct timespec	timeout;
	long			delay;

	data = coder->data;
	delay = get_cooldown_wait(coder);
	if (delay == 0)
		delay = 1000;
	clock_gettime(CLOCK_REALTIME, &timeout);
	add_us(&timeout, delay);
	pthread_cond_timedwait(&data->scheduler_cond,
		&data->scheduler_mutex, &timeout);
}
