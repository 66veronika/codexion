/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   start_barrier.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	wait_for_start(t_data *data)
{
	int	stopped;

	pthread_mutex_lock(&data->state_mutex);
	while (!data->started && !data->stopped)
		pthread_cond_wait(&data->start_cond, &data->state_mutex);
	stopped = data->stopped;
	pthread_mutex_unlock(&data->state_mutex);
	return (stopped);
}
