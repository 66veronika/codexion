/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 20:11:07 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	has_priority(t_data *data, t_request *a, t_request *b)
{
	if (data->scheduler == EDF && a->deadline_us != b->deadline_us)
		return (a->deadline_us < b->deadline_us);
	return (a->sequence < b->sequence);
}

/* Each dongle sits between two coders, so its min-heap holds at most 2. */
int	heap_push(t_data *data, t_heap *heap, t_request *req)
{
	t_request	*tmp;

	if (heap->size == 2)
		return (1);
	heap->items[heap->size] = req;
	heap->size++;
	if (heap->size == 2 && has_priority(data, req, heap->items[0]))
	{
		tmp = heap->items[0];
		heap->items[0] = req;
		heap->items[1] = tmp;
	}
	return (0);
}

t_request	*heap_peek(t_heap *heap)
{
	if (heap->size == 0)
		return (NULL);
	return (heap->items[0]);
}

void	heap_pop(t_heap *heap)
{
	if (heap->size == 0)
		return ;
	heap->size--;
	if (heap->size == 1)
		heap->items[0] = heap->items[1];
	heap->items[heap->size] = NULL;
}
