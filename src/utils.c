/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 21:35:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_time_us(void)
{
	struct timespec	ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return (-1);
	return (ts.tv_sec * 1000000L + ts.tv_nsec / 1000L);
}

int	sleep_until(t_data *data, long target_us)
{
	long	rem;

	while (!is_stopped(data))
	{
		rem = target_us - get_time_us();
		if (rem <= 0)
			return (0);
		if (rem > 2000)
			usleep(1000);
		else if (rem > 100)
			usleep(rem / 2);
		else
		{
			while (get_time_us() < target_us)
				;
			return (0);
		}
	}
	return (1);
}

static int	append_num(char *buf, long n, int len)
{
	if (n >= 10)
		len = append_num(buf, n / 10, len);
	buf[len++] = '0' + n % 10;
	return (len);
}

void	print_log(t_data *data, int id, const char *msg, long now_us)
{
	char	buf[128];
	int		len;
	int		i;
	ssize_t	w;

	len = append_num(buf, (now_us - data->start_time_us) / 1000, 0);
	buf[len++] = ' ';
	len = append_num(buf, id, len);
	buf[len++] = ' ';
	i = 0;
	while (msg[i] && len < 127)
		buf[len++] = msg[i++];
	buf[len++] = '\n';
	i = 0;
	while (i < len)
	{
		w = write(STDOUT_FILENO, buf + i, len - i);
		if (w <= 0)
		{
			data->stopped = 1;
			return ;
		}
		i += w;
	}
}

void	print_compile(t_data *data, int id, long now_us)
{
	print_log(data, id, "has taken a dongle", now_us);
	if (!data->stopped)
		print_log(data, id, "has taken a dongle", now_us);
	if (!data->stopped)
		print_log(data, id, "is compiling", now_us);
}
