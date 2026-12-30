/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	append_number(char *line, long number, int length)
{
	if (number >= 10)
		length = append_number(line, number / 10, length);
	line[length++] = '0' + number % 10;
	return (length);
}

static int	write_line(char *line, int length)
{
	ssize_t	written;
	int		offset;

	offset = 0;
	while (offset < length)
	{
		written = write(STDOUT_FILENO, line + offset, length - offset);
		if (written <= 0)
			return (1);
		offset += written;
	}
	return (0);
}

int	write_log(long timestamp, int id, char *message)
{
	char	line[128];
	int		length;
	int		i;

	length = append_number(line, timestamp, 0);
	line[length++] = ' ';
	length = append_number(line, id, length);
	line[length++] = ' ';
	i = 0;
	while (message[i] && length < 127)
		line[length++] = message[i++];
	line[length++] = '\n';
	return (write_line(line, length));
}

void	log_action(t_coder *coder, char *message)
{
	t_data	*data;

	data = coder->data;
	pthread_mutex_lock(&data->state_mutex);
	if (!data->stopped)
	{
		pthread_mutex_lock(&data->log_mutex);
		if (write_log(get_time_ms() - data->start_time, coder->id, message))
			data->stopped = 1;
		pthread_mutex_unlock(&data->log_mutex);
	}
	pthread_mutex_unlock(&data->state_mutex);
}

void	log_compile(t_coder *coder)
{
	t_data	*data;
	long	now;

	data = coder->data;
	pthread_mutex_lock(&data->state_mutex);
	if (!data->stopped)
	{
		pthread_mutex_lock(&data->log_mutex);
		now = get_time_ms() - data->start_time;
		if (write_log(now, coder->id, "has taken a dongle")
			|| write_log(now, coder->id, "has taken a dongle")
			|| write_log(now, coder->id, "is compiling"))
			data->stopped = 1;
		pthread_mutex_unlock(&data->log_mutex);
	}
	pthread_mutex_unlock(&data->state_mutex);
}
