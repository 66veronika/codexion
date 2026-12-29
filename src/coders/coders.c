/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coders.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 17:04:45 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/04 17:56:03 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	init_coders(t_data *data)
{
	int	i;

	if ((size_t)data->number_of_coders > (size_t)-1
		/ (sizeof(t_coder) + sizeof(t_dongle) + sizeof(t_request)))
		return (1);
	data->coders = malloc(sizeof(t_coder) * data->number_of_coders);
	if (!data->coders)
		return (1);
	i = 0;
	while (i < data->number_of_coders)
	{
		data->coders[i].id = i + 1;
		data->coders[i].compiles_done = 0;
		data->coders[i].heap_index = -1;
		data->coders[i].last_compile_start = 0;
		data->coders[i].data = data;
		i++;
	}
	return (0);
}
