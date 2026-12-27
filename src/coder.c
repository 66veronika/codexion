/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 21:01:33 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/26 08:51:27 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	increment_compiles(t_coder *coder)
{
	pthread_mutex_lock(&coder->data->state_mutex);
	if (!coder->data->stopped && coder->compiles_done
		< coder->data->number_of_compiles_required)
		coder->compiles_done++;
	pthread_mutex_unlock(&coder->data->state_mutex);
}

static int	compile(t_coder *coder)
{
	t_data	*data;
	int		result;

	data = coder->data;
	if (acquire_dongles(coder) != 0)
		return (1);
	if (update_compile_time(data, coder) != 0)
	{
		release_dongles(coder);
		return (1);
	}
	log_action(coder, "has taken a dongle");
	log_action(coder, "has taken a dongle");
	log_action(coder, "is compiling");
	result = simulation_sleep(data, data->time_to_compile);
	if (result == 0)
		increment_compiles(coder);
	release_dongles(coder);
	return (result);
}

static int	debug_and_refactor(t_coder *coder)
{
	t_data	*data;

	data = coder->data;
	log_action(coder, "is debugging");
	if (simulation_sleep(data, data->time_to_debug) != 0)
		return (1);
	log_action(coder, "is refactoring");
	if (simulation_sleep(data, data->time_to_refactor) != 0)
		return (1);
	return (0);
}

static void	single_coder(t_coder *coder)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->scheduler_mutex);
	pthread_mutex_lock(&coder->left_dongle->mutex);
	coder->left_dongle->in_use = 1;
	pthread_mutex_unlock(&data->scheduler_mutex);
	log_action(coder, "has taken a dongle");
	while (!simulation_stopped(data))
		usleep(500);
	pthread_mutex_lock(&data->scheduler_mutex);
	coder->left_dongle->available_at = get_time_ms()
		+ data->dongle_cooldown;
	coder->left_dongle->in_use = 0;
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	pthread_cond_broadcast(&data->scheduler_cond);
	pthread_mutex_unlock(&data->scheduler_mutex);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_data	*data;

	coder = (t_coder *)arg;
	data = coder->data;
	if (wait_for_start(data))
		return (NULL);
	if (data->number_of_compiles_required == 0)
		return (NULL);
	if (data->number_of_coders == 1)
	{
		single_coder(coder);
		return (NULL);
	}
	while (!simulation_stopped(data))
	{
		if (compile(coder) != 0)
			break ;
		if (debug_and_refactor(coder) != 0)
			break ;
	}
	return (NULL);
}
