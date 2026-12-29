/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	request_has_priority(t_data *data, t_request *a, t_request *b)
{
	if (data->scheduler == EDF)
	{
		if (a->deadline < b->deadline)
			return (1);
		if (a->deadline > b->deadline)
			return (0);
	}
	return (a->sequence < b->sequence);
}

void	heap_swap(t_request *a, t_request *b)
{
	t_request	temp;
	int			index;

	index = a->coder->heap_index;
	a->coder->heap_index = b->coder->heap_index;
	b->coder->heap_index = index;
	temp = *a;
	*a = *b;
	*b = temp;
}

void	heap_sift_down(t_data *data, int i)
{
	int			left;
	int			right;
	int			best;
	t_request	*r;

	r = data->heap.requests;
	while (i < data->heap.size / 2)
	{
		left = 2 * i + 1;
		right = 2 * i + 2;
		best = i;
		if (request_has_priority(data, &r[left], &r[best]))
			best = left;
		if (right < data->heap.size
			&& request_has_priority(data, &r[right], &r[best]))
			best = right;
		if (best == i)
			break ;
		heap_swap(&r[i], &r[best]);
		i = best;
	}
}
