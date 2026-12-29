/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_start.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	enqueue_group(t_data *data, int i)
{
	t_request	request;

	while (i < data->number_of_coders)
	{
		request.coder = &data->coders[i];
		request.deadline = data->start_time + data->time_to_burnout;
		request.sequence = data->next_sequence++;
		heap_push(data, request);
		if (data->number_of_coders - i <= 2)
			break ;
		i += 2;
	}
}

void	prepare_initial_requests(t_data *data)
{
	if (data->scheduler != EDF || data->number_of_coders == 1
		|| data->number_of_compiles_required == 0)
		return ;
	enqueue_group(data, 0);
	enqueue_group(data, 1);
}

/* Space initial odd-ring grants; later requests use normal EDF arbitration. */
long	initial_request_wait(t_data *data, t_request *request)
{
	long	slots;
	long	spacing;
	long	offset;

	if (data->scheduler != EDF || data->number_of_coders < 3
		|| data->number_of_coders % 2 == 0
		|| request->sequence >= data->number_of_coders)
		return (0);
	slots = data->number_of_coders / 2;
	spacing = (long)data->time_to_compile + data->dongle_cooldown;
	offset = (request->sequence * spacing + slots - 1) / slots;
	offset -= get_time_ms() - data->start_time;
	if (offset > 0)
		return (offset);
	return (0);
}

int	initial_request_ready(t_data *data, t_request *request)
{
	return (initial_request_wait(data, request) == 0);
}
