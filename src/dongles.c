/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongles.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	dongle_ready(t_dongle *d, long now_us, t_request *req)
{
	int	ok;

	pthread_mutex_lock(&d->mutex);
	ok = (!d->in_use && now_us >= d->available_at_us
			&& heap_peek(&d->heap) == req);
	pthread_mutex_unlock(&d->mutex);
	return (ok);
}

int	can_take_dongles(t_coder *coder, long now_us)
{
	if (!coder->queued || now_us < coder->ready_at_us)
		return (0);
	if (coder->left == coder->right)
		return (0);
	if (!dongle_ready(coder->left, now_us, &coder->request))
		return (0);
	return (dongle_ready(coder->right, now_us, &coder->request));
}

int	queue_request(t_coder *coder, long deadline_us)
{
	if (coder->queued || coder->left == coder->right)
		return (1);
	coder->request.coder = coder;
	coder->request.deadline_us = deadline_us;
	coder->request.sequence = coder->data->next_sequence++;
	pthread_mutex_lock(&coder->left->mutex);
	heap_push(coder->data, &coder->left->heap, &coder->request);
	pthread_mutex_unlock(&coder->left->mutex);
	pthread_mutex_lock(&coder->right->mutex);
	heap_push(coder->data, &coder->right->heap, &coder->request);
	pthread_mutex_unlock(&coder->right->mutex);
	coder->queued = 1;
	return (0);
}

void	take_dongles(t_coder *coder, long now_us)
{
	pthread_mutex_lock(&coder->left->mutex);
	heap_pop(&coder->left->heap);
	coder->left->in_use = 1;
	pthread_mutex_unlock(&coder->left->mutex);
	pthread_mutex_lock(&coder->right->mutex);
	heap_pop(&coder->right->heap);
	coder->right->in_use = 1;
	pthread_mutex_unlock(&coder->right->mutex);
	coder->queued = 0;
	coder->ready_at_us = 0;
	coder->last_compile_us = now_us;
}

void	release_dongles(t_coder *coder)
{
	t_data	*data;
	long	avail;

	data = coder->data;
	pthread_mutex_lock(&data->mutex);
	avail = get_time_us() + (long)data->dongle_cooldown * 1000;
	if (data->dongle_cooldown > 0)
		avail++;
	pthread_mutex_lock(&coder->left->mutex);
	coder->left->in_use = 0;
	coder->left->available_at_us = avail;
	pthread_mutex_unlock(&coder->left->mutex);
	if (coder->right != coder->left)
	{
		pthread_mutex_lock(&coder->right->mutex);
		coder->right->in_use = 0;
		coder->right->available_at_us = avail;
		pthread_mutex_unlock(&coder->right->mutex);
	}
	pthread_cond_broadcast(&data->cond);
	pthread_mutex_unlock(&data->mutex);
}
