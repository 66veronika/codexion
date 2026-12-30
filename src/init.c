/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	destroy_dongles(t_data *data, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_mutex_destroy(&data->dongles[i].mutex);
		i++;
	}
	free(data->dongles);
	data->dongles = NULL;
}

static int	init_dongles(t_data *data)
{
	int	i;

	if ((size_t)data->num_coders > (size_t)-1
		/ (sizeof(t_coder) + sizeof(t_dongle)))
		return (1);
	data->dongles = malloc(sizeof(t_dongle) * data->num_coders);
	if (!data->dongles)
		return (1);
	memset(data->dongles, 0, sizeof(t_dongle) * data->num_coders);
	i = 0;
	while (i < data->num_coders)
	{
		if (pthread_mutex_init(&data->dongles[i].mutex, NULL) != 0)
		{
			destroy_dongles(data, i);
			return (1);
		}
		i++;
	}
	return (0);
}

static int	init_coders(t_data *data)
{
	int	i;

	data->coders = malloc(sizeof(t_coder) * data->num_coders);
	if (!data->coders)
		return (1);
	memset(data->coders, 0, sizeof(t_coder) * data->num_coders);
	i = 0;
	while (i < data->num_coders)
	{
		data->coders[i].id = i + 1;
		data->coders[i].data = data;
		data->coders[i].left = &data->dongles[i];
		data->coders[i].right = &data->dongles[(i + 1) % data->num_coders];
		i++;
	}
	return (0);
}

int	init_data(t_data *data)
{
	if (pthread_mutex_init(&data->mutex, NULL) != 0)
		return (1);
	if (pthread_cond_init(&data->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&data->mutex);
		return (1);
	}
	if (init_dongles(data) != 0)
	{
		pthread_cond_destroy(&data->cond);
		pthread_mutex_destroy(&data->mutex);
		return (1);
	}
	if (init_coders(data) != 0)
	{
		destroy_dongles(data, data->num_coders);
		pthread_cond_destroy(&data->cond);
		pthread_mutex_destroy(&data->mutex);
		return (1);
	}
	return (0);
}

void	cleanup_data(t_data *data)
{
	if (data->dongles)
		destroy_dongles(data, data->num_coders);
	free(data->coders);
	data->coders = NULL;
	pthread_cond_destroy(&data->cond);
	pthread_mutex_destroy(&data->mutex);
}
