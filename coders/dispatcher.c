/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dispatcher.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dispatcher.h"
#include "aux_time.h"
#include "scheduler.h"

static void	dispatch_grants(t_sim *sim)
{
	t_request	req;
	long long	now;
	int			deferred_n;

	now = aux_now_ms();
	deferred_n = 0;
	clear_reserved(sim);
	while (sched_pop(sim, &sim->requests, &req))
	{
		if (!sim->stop && try_grant(sim, &req, now))
			continue ;
		sim->deferred[deferred_n] = req;
		deferred_n++;
	}
	while (deferred_n > 0)
	{
		deferred_n--;
		sched_push(sim, &sim->requests, &sim->deferred[deferred_n]);
	}
}

static long long	next_cooldown(t_sim *sim, long long now)
{
	int			i;
	long long	best;
	long long	until;

	best = 0;
	i = 0;
	while (i < sim->args.n_coders)
	{
		until = sim->dongles[i].cooldown_until;
		if (sim->dongles[i].available && until > now
			&& (best == 0 || until < best))
			best = until;
		i++;
	}
	return (best);
}

static void	wait_dispatch(t_sim *sim)
{
	struct timespec	ts;
	long long		until;

	if (sim->requests.size == 0)
	{
		pthread_cond_wait(&sim->dispatch_cond, &sim->state_mutex);
		return ;
	}
	until = next_cooldown(sim, aux_now_ms());
	if (until == 0)
	{
		pthread_cond_wait(&sim->dispatch_cond, &sim->state_mutex);
		return ;
	}
	aux_ms_to_ts(until, &ts);
	pthread_cond_timedwait(&sim->dispatch_cond, &sim->state_mutex, &ts);
}

void	dispatcher_wake_all(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
	{
		pthread_cond_broadcast(&sim->coders[i].grant_cond);
		i++;
	}
	pthread_cond_broadcast(&sim->dispatch_cond);
}

void	*dispatcher_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	pthread_mutex_lock(&sim->state_mutex);
	while (!sim->stop)
	{
		dispatch_grants(sim);
		if (!sim->stop)
			wait_dispatch(sim);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (NULL);
}
