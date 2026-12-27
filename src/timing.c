#include "codexion.h"

long	get_time_ms(void)
{
	struct timespec	ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return (-1);
	return (ts.tv_sec * 1000L + ts.tv_nsec / 1000000L);
}

int	simulation_sleep(t_data *data, long duration)
{
	long	start;

	start = get_time_ms();
	while (!simulation_stopped(data))
	{
		if (get_time_ms() - start >= duration)
			return (0);
		usleep(500);
	}
	return (1);
}

int	update_compile_time(t_data *data, t_coder *coder)
{
	long	now;

	pthread_mutex_lock(&data->state_mutex);
	now = get_time_ms();
	if (data->stopped || now - coder->last_compile_start
		>= data->time_to_burnout)
	{
		pthread_mutex_unlock(&data->state_mutex);
		return (1);
	}
	coder->last_compile_start = now;
	pthread_mutex_unlock(&data->state_mutex);
	return (0);
}