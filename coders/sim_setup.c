/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim_setup.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "sim.h"
#include "dongle.h"
#include "sim_internal.h"
#include <stdlib.h>

static void	destroy_coder_conds(t_sim *sim, int count)
{
	while (--count >= 0)
		pthread_cond_destroy(&sim->coders[count].grant_cond);
	sim->coders_ready = 0;
}

int	init_coders(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].left = i;
		sim->coders[i].right = (i + 1) % sim->args.n_coders;
		sim->coders[i].last_compile_start = 0;
		sim->coders[i].compiles_done = 0;
		sim->coders[i].grant = 0;
		sim->coders[i].state = ST_TAKING;
		sim->coders[i].sim = sim;
		if (pthread_cond_init(&sim->coders[i].grant_cond, NULL) != 0)
			return (destroy_coder_conds(sim, i), -1);
		sim->coders_ready = i + 1;
		i++;
	}
	return (0);
}

int	init_dongles(t_sim *sim, int n)
{
	int	i;

	i = 0;
	while (i < n)
	{
		if (!dongle_init(&sim->dongles[i], i))
		{
			while (--i >= 0)
				dongle_destroy(&sim->dongles[i]);
			sim->dongles_ready = 0;
			free(sim->dongles);
			sim->dongles = NULL;
			return (-1);
		}
		sim->dongles_ready = i + 1;
		i++;
	}
	return (0);
}
