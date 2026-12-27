#include "codexion.h"

static int	dongle_is_available(t_dongle *dongle, long now)
{
	if (dongle->in_use)
		return (0);
	if (now < dongle->available_at)
		return (0);
	return (1);
}

int	can_acquire_dongles(t_coder *coder)
{
	long	now;

	if (coder->left_dongle == coder->right_dongle)
		return (0);
	now = get_time_ms();
	if (!dongle_is_available(coder->left_dongle, now))
		return (0);
	if (!dongle_is_available(coder->right_dongle, now))
		return (0);
	return (1);
}

void	reserve_dongles(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	pthread_mutex_lock(&coder->right_dongle->mutex);
	coder->left_dongle->in_use = 1;
	coder->right_dongle->in_use = 1;
}

void	release_dongles(t_coder *coder)
{
	t_data	*data;
	long	available;

	data = coder->data;
	pthread_mutex_lock(&data->scheduler_mutex);
	available = get_time_ms() + data->dongle_cooldown;
	coder->left_dongle->available_at = available;
	coder->right_dongle->available_at = available;
	coder->left_dongle->in_use = 0;
	coder->right_dongle->in_use = 0;
	pthread_mutex_unlock(&coder->left_dongle->mutex);
	pthread_mutex_unlock(&coder->right_dongle->mutex);
	pthread_cond_broadcast(&data->scheduler_cond);
	pthread_mutex_unlock(&data->scheduler_mutex);
}
