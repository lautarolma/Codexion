/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "sim.h"
#include "dongle.h"
#include <stdlib.h>
#include <string.h>

static int	init_mutexes(t_sim *sim)
{
	if (pthread_mutex_init(&sim->state_mutex, NULL) != 0)
		return (-1);
	if (pthread_cond_init(&sim->state_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->state_mutex);
		return (-1);
	}
	if (pthread_mutex_init(&sim->log_mutex, NULL) != 0)
	{
		pthread_cond_destroy(&sim->state_cond);
		pthread_mutex_destroy(&sim->state_mutex);
		return (-1);
	}
	return (0);
}

static void	init_coders(t_sim *sim)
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
		sim->coders[i].state = ST_TAKING;
		sim->coders[i].sim = sim;
		i++;
	}
}

static int	init_dongles(t_sim *sim, int n)
{
	int			i;
	t_waiter	*slice;

	i = 0;
	while (i < n)
	{
		slice = sim->waiter_pool + (i * n);
		if (!dongle_init(&sim->dongles[i], i, slice, n))
		{
			while (--i >= 0)
				dongle_destroy(&sim->dongles[i]);
			free(sim->dongles);
			sim->dongles = NULL;
			return (-1);
		}
		i++;
	}
	return (0);
}

int	sim_init(t_sim *sim, t_args *args)
{
	int	n;
	int	pool;

	memset(sim, 0, sizeof(*sim));
	sim->args = *args;
	n = sim->args.n_coders;
	if (init_mutexes(sim) != 0)
		return (-1);
	if (n > 0 && n > 2147483647 / n)
		return (sim_destroy(sim), -1);
	pool = n * n;
	sim->coders = malloc(sizeof(t_coder) * n);
	sim->dongles = malloc(sizeof(t_dongle) * n);
	sim->waiter_pool = malloc(sizeof(t_waiter) * pool);
	if (!sim->coders || !sim->dongles || !sim->waiter_pool)
		return (sim_destroy(sim), -1);
	init_coders(sim);
	if (init_dongles(sim, n) != 0)
		return (sim_destroy(sim), -1);
	return (0);
}

void	sim_destroy(t_sim *sim)
{
	int	i;

	if (sim->dongles)
	{
		i = 0;
		while (i < sim->args.n_coders)
			dongle_destroy(&sim->dongles[i++]);
		free(sim->dongles);
	}
	free(sim->coders);
	free(sim->waiter_pool);
	pthread_mutex_destroy(&sim->log_mutex);
	pthread_cond_destroy(&sim->state_cond);
	pthread_mutex_destroy(&sim->state_mutex);
	memset(sim, 0, sizeof(*sim));
}
