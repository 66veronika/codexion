/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 21:01:33 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	log_state(t_coder *coder, const char *msg)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->mutex);
	if (!data->stopped)
		print_log(data, coder->id, msg, get_time_us());
	pthread_mutex_unlock(&data->mutex);
}

static int	do_compile(t_coder *coder)
{
	t_data	*data;
	long	start_us;
	int		stopped;

	data = coder->data;
	if (acquire_dongles(coder, &start_us) != 0)
		return (1);
	stopped = sleep_until(data, start_us + (long)data->time_to_compile * 1000);
	if (!stopped)
	{
		pthread_mutex_lock(&data->mutex);
		if (!data->stopped && coder->compiles_done < data->compiles_required)
			coder->compiles_done++;
		pthread_mutex_unlock(&data->mutex);
	}
	release_dongles(coder);
	return (stopped);
}

static int	do_debug_refactor(t_coder *coder)
{
	t_data	*data;
	long	start_us;

	data = coder->data;
	start_us = get_time_us();
	log_state(coder, "is debugging");
	if (sleep_until(data, start_us + (long)data->time_to_debug * 1000))
		return (1);
	start_us = get_time_us();
	log_state(coder, "is refactoring");
	return (sleep_until(data,
			start_us + (long)data->time_to_refactor * 1000));
}

static void	single_coder(t_coder *coder)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->mutex);
	pthread_mutex_lock(&coder->left->mutex);
	coder->left->in_use = 1;
	pthread_mutex_unlock(&coder->left->mutex);
	if (!data->stopped)
		print_log(data, coder->id, "has taken a dongle", get_time_us());
	while (!data->stopped)
		pthread_cond_wait(&data->cond, &data->mutex);
	pthread_mutex_unlock(&data->mutex);
	release_dongles(coder);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_data	*data;

	coder = (t_coder *)arg;
	data = coder->data;
	if (wait_for_start(data))
		return (NULL);
	if (data->num_coders == 1)
	{
		single_coder(coder);
		return (NULL);
	}
	while (!is_stopped(data))
	{
		if (do_compile(coder) != 0)
			break ;
		if (do_debug_refactor(coder) != 0)
			break ;
	}
	return (NULL);
}
