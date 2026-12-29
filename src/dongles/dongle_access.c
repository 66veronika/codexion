/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_access.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	dongle_is_available(t_dongle *dongle, long now)
{
	int	available;

	pthread_mutex_lock(&dongle->mutex);
	available = !dongle->in_use && now >= dongle->available_at_us;
	pthread_mutex_unlock(&dongle->mutex);
	return (available);
}

int	can_acquire_dongles(t_coder *coder)
{
	long	now;

	if (coder->left_dongle == coder->right_dongle)
		return (0);
	now = get_time_us();
	if (!dongle_is_available(coder->left_dongle, now))
		return (0);
	return (dongle_is_available(coder->right_dongle, now));
}

void	set_dongle_state(t_dongle *dongle, int in_use, long available)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->in_use = in_use;
	if (!in_use)
		dongle->available_at_us = available;
	pthread_mutex_unlock(&dongle->mutex);
}

void	reserve_dongles(t_coder *coder)
{
	set_dongle_state(coder->left_dongle, 1, 0);
	set_dongle_state(coder->right_dongle, 1, 0);
}

void	release_dongles(t_coder *coder)
{
	t_data	*data;
	long	available;

	data = coder->data;
	pthread_mutex_lock(&data->scheduler_mutex);
	available = get_time_us() + (long)data->dongle_cooldown * 1000;
	if (data->dongle_cooldown > 0)
		available++;
	set_dongle_state(coder->left_dongle, 0, available);
	if (coder->right_dongle != coder->left_dongle)
		set_dongle_state(coder->right_dongle, 0, available);
	pthread_cond_broadcast(&data->scheduler_cond);
	pthread_mutex_unlock(&data->scheduler_mutex);
}
