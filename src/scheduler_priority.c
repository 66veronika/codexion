/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_priority.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	share_dongles(t_coder *a, t_coder *b)
{
	if (a->left_dongle == b->left_dongle)
		return (1);
	if (a->left_dongle == b->right_dongle)
		return (1);
	if (a->right_dongle == b->left_dongle)
		return (1);
	if (a->right_dongle == b->right_dongle)
		return (1);
	return (0);
}

int	has_conflicting_priority(t_data *data, t_request *request)
{
	int			i;
	t_request	*other;

	i = 0;
	while (i < data->heap.size)
	{
		other = &data->heap.requests[i];
		if (other != request
			&& share_dongles(other->coder, request->coder)
			&& request_has_priority(data, other, request))
			return (1);
		i++;
	}
	return (0);
}
