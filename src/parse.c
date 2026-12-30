/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 19:15:49 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/30 18:00:00 by veronikasko      ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_error(const char *msg)
{
	fprintf(stderr, "Error: %s\n", msg);
	return (1);
}

static int	parse_int(const char *str, int *out)
{
	int	i;
	int	num;

	if (!str || str[0] == '\0')
		return (parse_error("argument is empty"));
	i = 0;
	num = 0;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (parse_error("argument is not a valid integer"));
		if (num > (INT_MAX - (str[i] - '0')) / 10)
			return (parse_error("number is too large"));
		num = num * 10 + (str[i++] - '0');
	}
	*out = num;
	return (0);
}

static int	parse_scheduler(const char *str, t_scheduler *out)
{
	if (strcmp(str, "fifo") == 0)
		*out = FIFO;
	else if (strcmp(str, "edf") == 0)
		*out = EDF;
	else
		return (parse_error("invalid scheduler"));
	return (0);
}

int	parse_args(int argc, char **argv, t_data *data)
{
	if (argc != 9)
		return (parse_error("expected 8 arguments"));
	if (parse_int(argv[1], &data->num_coders)
		|| parse_int(argv[2], &data->time_to_burnout)
		|| parse_int(argv[3], &data->time_to_compile)
		|| parse_int(argv[4], &data->time_to_debug)
		|| parse_int(argv[5], &data->time_to_refactor)
		|| parse_int(argv[6], &data->compiles_required)
		|| parse_int(argv[7], &data->dongle_cooldown)
		|| parse_scheduler(argv[8], &data->scheduler))
		return (1);
	if (data->num_coders < 1)
		return (parse_error("expected at least one coder"));
	return (0);
}
