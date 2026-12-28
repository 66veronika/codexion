/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   threads.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	start_coders(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->number_of_coders)
	{
		if (pthread_create(&data->coders[i].thread, NULL,
				coder_routine, &data->coders[i]) != 0)
		{
			fprintf(stderr, "Error: could not create coder thread %d\n", i + 1);
			stop_simulation(data);
			while (i > 0)
				pthread_join(data->coders[--i].thread, NULL);
			return (1);
		}
		i++;
	}
	return (0);
}

int	start_threads(t_data *data)
{
	if (start_coders(data) != 0)
		return (1);
	if (pthread_create(&data->monitor, NULL, monitor_routine, data) != 0)
	{
		fprintf(stderr, "Error: could not create monitor thread\n");
		stop_simulation(data);
		join_threads(data);
		return (1);
	}
	return (0);
}

void	join_threads(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->number_of_coders)
	{
		pthread_join(data->coders[i].thread, NULL);
		i++;
	}
}
