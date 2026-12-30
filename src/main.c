/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	stop_and_join(t_data *data, int count)
{
	pthread_mutex_lock(&data->mutex);
	data->stopped = 1;
	pthread_cond_broadcast(&data->cond);
	pthread_mutex_unlock(&data->mutex);
	while (count > 0)
		pthread_join(data->coders[--count].thread, NULL);
}

static int	create_threads(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->num_coders)
	{
		if (pthread_create(&data->coders[i].thread, NULL,
				coder_routine, &data->coders[i]) != 0)
		{
			fprintf(stderr, "Error: thread creation failed\n");
			stop_and_join(data, i);
			return (1);
		}
		i++;
	}
	if (pthread_create(&data->monitor, NULL, monitor_routine, data) != 0)
	{
		fprintf(stderr, "Error: thread creation failed\n");
		stop_and_join(data, data->num_coders);
		return (1);
	}
	return (0);
}

static void	start_simulation(t_data *data)
{
	int	i;

	pthread_mutex_lock(&data->mutex);
	data->start_time_us = get_time_us();
	i = 0;
	while (i < data->num_coders)
	{
		data->coders[i].last_compile_us = data->start_time_us;
		i++;
	}
	prepare_initial_requests(data);
	data->started = 1;
	pthread_cond_broadcast(&data->cond);
	pthread_mutex_unlock(&data->mutex);
}

int	main(int argc, char **argv)
{
	t_data	data;
	int		i;

	memset(&data, 0, sizeof(data));
	if (parse_args(argc, argv, &data) != 0)
		return (1);
	if (data.compiles_required == 0)
		return (0);
	if (init_data(&data) != 0)
	{
		fprintf(stderr, "Error: initialization failed\n");
		return (1);
	}
	if (create_threads(&data) != 0)
	{
		cleanup_data(&data);
		return (1);
	}
	start_simulation(&data);
	i = 0;
	while (i < data.num_coders)
		pthread_join(data.coders[i++].thread, NULL);
	pthread_join(data.monitor, NULL);
	cleanup_data(&data);
	return (0);
}
