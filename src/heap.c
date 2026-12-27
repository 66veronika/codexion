#include "codexion.h"

int	init_heap(t_data *data)
{
	data->heap.size = 0;
	data->heap.capacity = data->number_of_coders;
	data->heap.requests = malloc(sizeof(t_request) * data->heap.capacity);
	if (!data->heap.requests)
		return (1);
	return (0);
}

void	cleanup_heap(t_data *data)
{
	free(data->heap.requests);
	data->heap.requests = NULL;
	data->heap.size = 0;
	data->heap.capacity = 0;
}

int	heap_push(t_data *data, t_request request)
{
	int	i;
	int	parent;

	if (data->heap.size >= data->heap.capacity)
		return (1);
	i = data->heap.size;
	data->heap.requests[i] = request;
	data->heap.size++;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!request_has_priority(data, &data->heap.requests[i],
				&data->heap.requests[parent]))
			break ;
		heap_swap(&data->heap.requests[i],
			&data->heap.requests[parent]);
		i = parent;
	}
	return (0);
}
int	heap_pop(t_data *data, t_request *request)
{
	if (data->heap.size == 0)
		return (1);
	*request = data->heap.requests[0];
	data->heap.size--;
	if (data->heap.size > 0)
	{
		data->heap.requests[0]
			= data->heap.requests[data->heap.size];
		heap_sift_down(data, 0);
	}
	return (0);
}

t_request	*heap_peek(t_data *data)
{
	if (data->heap.size == 0)
		return (NULL);
	return (&data->heap.requests[0]);
}
