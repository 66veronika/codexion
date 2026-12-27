#include "codexion.h"

int	start_threads(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->number_of_coders)
	{
		if (pthread_create(&data->coders[i].thread, NULL,
				coder_routine, &data->coders[i]) != 0)
		{
			stop_simulation(data);
			while (i > 0)
			{
				i--;
				pthread_join(data->coders[i].thread, NULL);
			}
			return (1);
		}
		i++;
	}
	if (pthread_create(&data->monitor, NULL, monitor_routine, data) != 0)
	{
		stop_simulation(data);
		join_threads(data);
		return (1);
	}
	return (0);
}

void	join_threads(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->number_of_coders)
	{
		pthread_join(data->coders[i].thread, NULL);
		i++;
	}
}
