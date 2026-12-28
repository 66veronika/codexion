/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	init_all(t_data *data)
{
	if ((size_t)data->number_of_coders > (size_t)-1
		/ (sizeof(t_coder) + sizeof(t_dongle) + sizeof(t_request)))
		return (1);
	if (init_coders(data) != 0)
		return (1);
	if (init_dongles(data) != 0)
	{
		free(data->coders);
		return (1);
	}
	if (init_simulation(data) != 0)
	{
		cleanup_dongles(data);
		free(data->coders);
		return (1);
	}
	if (init_scheduler(data) != 0)
	{
		cleanup_simulation(data);
		cleanup_dongles(data);
		free(data->coders);
		return (1);
	}
	assign_dongles(data);
	return (0);
}

void	cleanup_all(t_data *data)
{
	cleanup_scheduler(data);
	cleanup_simulation(data);
	cleanup_dongles(data);
	free(data->coders);
}
