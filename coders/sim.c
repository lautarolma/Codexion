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
	if (pthread_cond_init(&sim->dispatch_cond, NULL) != 0)
	{
		pthread_cond_destroy(&sim->state_cond);
		pthread_mutex_destroy(&sim->state_mutex);
		return (-1);
	}
	if (pthread_mutex_init(&sim->log_mutex, NULL) != 0)
	{
		pthread_cond_destroy(&sim->dispatch_cond);
		pthread_cond_destroy(&sim->state_cond);
		pthread_mutex_destroy(&sim->state_mutex);
		return (-1);
	}
	return (0);
}

static void	destroy_coder_conds(t_sim *sim, int count)
{
	while (--count >= 0)
		pthread_cond_destroy(&sim->coders[count].grant_cond);
	sim->coders_ready = 0;
}

static int	init_coders(t_sim *sim)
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

static int	init_dongles(t_sim *sim, int n)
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

static int	alloc_storage(t_sim *sim, int n)
{
	sim->coders = malloc(sizeof(t_coder) * n);
	sim->dongles = malloc(sizeof(t_dongle) * n);
	sim->request_pool = malloc(sizeof(t_request) * n);
	sim->deferred = malloc(sizeof(t_request) * n);
	if (!sim->coders || !sim->dongles || !sim->request_pool
		|| !sim->deferred)
		return (-1);
	sim->requests.items = sim->request_pool;
	sim->requests.size = 0;
	sim->requests.cap = n;
	return (0);
}

int	sim_init(t_sim *sim, t_args *args)
{
	int	n;

	memset(sim, 0, sizeof(*sim));
	sim->args = *args;
	n = sim->args.n_coders;
	if (init_mutexes(sim) != 0)
		return (-1);
	if (n <= 0 || n > 2147483647 / (int)sizeof(t_request))
		return (sim_destroy(sim), -1);
	if (alloc_storage(sim, n) != 0)
		return (sim_destroy(sim), -1);
	if (init_coders(sim) != 0)
		return (sim_destroy(sim), -1);
	if (init_dongles(sim, n) != 0)
		return (sim_destroy(sim), -1);
	return (0);
}

static void	destroy_coders(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->coders_ready)
		pthread_cond_destroy(&sim->coders[i++].grant_cond);
	free(sim->coders);
}

void	sim_destroy(t_sim *sim)
{
	int	i;

	if (sim->dongles)
	{
		i = 0;
		while (i < sim->dongles_ready)
			dongle_destroy(&sim->dongles[i++]);
		free(sim->dongles);
	}
	if (sim->coders)
		destroy_coders(sim);
	free(sim->request_pool);
	free(sim->deferred);
	pthread_cond_destroy(&sim->dispatch_cond);
	pthread_mutex_destroy(&sim->log_mutex);
	pthread_cond_destroy(&sim->state_cond);
	pthread_mutex_destroy(&sim->state_mutex);
	memset(sim, 0, sizeof(*sim));
}
