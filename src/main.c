/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: veronikaskopova <veronikaskopova@studen    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 12:00:00 by vskopova          #+#    #+#             */
/*   Updated: 2026/12/27 12:00:00 by vskopova         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_data	data;

	memset(&data, 0, sizeof(data));
	if (parse_arguments(argc, argv, &data) != 0)
		return (1);
	if (data.number_of_compiles_required == 0)
		return (0);
	if (init_all(&data) != 0)
		return (fprintf(stderr, "Error: initialization failed\n"), 1);
	if (start_threads(&data) != 0)
	{
		cleanup_all(&data);
		return (1);
	}
	set_start_time(&data);
	join_threads(&data);
	pthread_join(data.monitor, NULL);
	cleanup_all(&data);
	return (0);
}
