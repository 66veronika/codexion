#include "codexion.h"

static long	get_cooldown_wait(t_coder *coder)
{
	long	available;
	long	now;

	if (coder->left_dongle->in_use
		|| coder->right_dongle->in_use)
		return (0);
	available = coder->left_dongle->available_at;
	if (coder->right_dongle->available_at > available)
		available = coder->right_dongle->available_at;
	now = get_time_ms();
	if (available > now)
		return (available - now);
	return (0);
}

static void	add_ms(struct timespec *ts, long ms)
{
	ts->tv_sec += ms / 1000;
	ts->tv_nsec += (ms % 1000) * 1000000L;
	if (ts->tv_nsec >= 1000000000L)
	{
		ts->tv_sec++;
		ts->tv_nsec -= 1000000000L;
	}
}

void	wait_for_turn(t_coder *coder)
{
	t_data			*data;
	struct timespec	timeout;
	long			delay;

	data = coder->data;
	delay = get_cooldown_wait(coder);
	if (delay == 0)
		delay = 1;
	clock_gettime(CLOCK_REALTIME, &timeout);
	add_ms(&timeout, delay);
	pthread_cond_timedwait(&data->scheduler_cond,
		&data->scheduler_mutex, &timeout);
}
