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

/* Descendants cannot outrank their root, so lower-priority branches stop. */
static int	branch_has_priority(t_data *data, t_request *request, int i)
{
	t_request	*other;

	if (i >= data->heap.size)
		return (0);
	other = &data->heap.requests[i];
	if (!request_has_priority(data, other, request))
		return (0);
	if (share_dongles(other->coder, request->coder))
		return (1);
	if (i >= data->heap.size / 2)
		return (0);
	return (branch_has_priority(data, request, 2 * i + 1)
		|| branch_has_priority(data, request, 2 * i + 2));
}

int	has_conflicting_priority(t_data *data, t_request *request)
{
	return (branch_has_priority(data, request, 0));
}
