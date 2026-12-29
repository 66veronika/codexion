/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	init_scheduler(t_data *data)
{
	data->next_sequence = 0;
	if (init_heap(data) != 0)
		return (1);
	if (pthread_mutex_init(&data->scheduler_mutex, NULL) != 0)
	{
		cleanup_heap(data);
		return (1);
	}
	if (pthread_cond_init(&data->scheduler_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&data->scheduler_mutex);
		cleanup_heap(data);
		return (1);
	}
	return (0);
}

void	cleanup_scheduler(t_data *data)
{
	pthread_cond_destroy(&data->scheduler_cond);
	pthread_mutex_destroy(&data->scheduler_mutex);
	cleanup_heap(data);
}
