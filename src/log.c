#include "codexion.h"

void	log_action(t_coder *coder, char *message)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->state_mutex);
	if (!data->stopped)
	{
		pthread_mutex_lock(&data->log_mutex);
		printf("%ld %d %s\n", get_time_ms() - data->start_time,
			coder->id, message);
		pthread_mutex_unlock(&data->log_mutex);
	}
	pthread_mutex_unlock(&data->state_mutex);
}
