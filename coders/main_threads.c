/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_threads.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "sim.h"
#include "coder.h"
#include "monitor.h"
#include "dispatcher.h"
#include "main_internal.h"
#include <stddef.h>

int	start_monitor(t_sim *sim)
{
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
		return (put_err("Error: could not create monitor thread\n"));
	sim->monitor_started = 1;
	return (0);
}

int	start_dispatcher(t_sim *sim)
{
	if (pthread_create(&sim->dispatcher, NULL,
			dispatcher_routine, sim) != 0)
		return (put_err("Error: could not create dispatcher thread\n"));
	sim->dispatcher_started = 1;
	return (0);
}

int	start_coders(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL,
				coder_routine, &sim->coders[i]) != 0)
		{
			put_err("Error: pthread_create failed\n");
			stop_sim(sim);
			while (--i >= 0)
				pthread_join(sim->coders[i].thread, NULL);
			return (-1);
		}
		i++;
	}
	return (0);
}

void	join_coders(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
		pthread_join(sim->coders[i++].thread, NULL);
}
