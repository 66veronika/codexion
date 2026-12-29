/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_remove.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_find(t_data *data, t_coder *coder)
{
	int	i;

	i = coder->heap_index;
	if (i < 0 || i >= data->heap.size
		|| data->heap.requests[i].coder != coder)
		return (-1);
	return (i);
}

static void	heap_sift_up(t_data *data, int i)
{
	int			parent;
	t_request	*r;

	r = data->heap.requests;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!request_has_priority(data, &r[i], &r[parent]))
			break ;
		heap_swap(&r[i], &r[parent]);
		i = parent;
	}
}

void	heap_remove(t_data *data, int i)
{
	t_request	*r;

	if (i < 0 || i >= data->heap.size)
		return ;
	r = data->heap.requests;
	r[i].coder->heap_index = -1;
	data->heap.size--;
	if (i == data->heap.size)
		return ;
	r[i] = r[data->heap.size];
	r[i].coder->heap_index = i;
	if (i > 0 && request_has_priority(data, &r[i], &r[(i - 1) / 2]))
		heap_sift_up(data, i);
	else
		heap_sift_down(data, i);
}
