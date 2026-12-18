/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dispatcher.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/18 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dispatcher.h"
#include "aux_time.h"
#include "scheduler.h"
#include <stddef.h>

typedef enum e_pair_state
{
	PS_BLOCKED,
	PS_COOLING,
	PS_READY
}	t_pair_state;

static void	fill_request(t_sim *sim, t_coder *coder, t_request *req)
{
	long long	start;

	req->coder_id = coder->id;
	req->seq = sim->next_seq++;
	start = coder->last_compile_start;
	if (start == 0)
		start = sim->start_ms;
	req->deadline = start + sim->args.t_burnout;
}

static bool	wait_grant_locked(t_sim *sim, t_coder *coder)
{
	t_request	req;

	fill_request(sim, coder, &req);
	if (!sched_push(sim, &sim->requests, &req))
		return (false);
	pthread_cond_broadcast(&sim->dispatch_cond);
	while (!coder->grant && !sim->stop)
		pthread_cond_wait(&coder->grant_cond, &sim->state_mutex);
	return (coder->grant != 0);
}

bool	request_wait_grant(t_sim *sim, t_coder *coder)
{
	bool	ok;

	pthread_mutex_lock(&sim->state_mutex);
	coder->grant = 0;
	if (sim->stop)
		ok = false;
	else
		ok = wait_grant_locked(sim, coder);
	pthread_mutex_unlock(&sim->state_mutex);
	return (ok);
}

static void	mark_taken(t_sim *sim, int idx, int holder)
{
	t_dongle	*d;

	d = &sim->dongles[idx];
	pthread_mutex_lock(&d->mutex);
	d->available = 0;
	d->holder = holder;
	pthread_mutex_unlock(&d->mutex);
}

static void	clear_reserved(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
	{
		sim->dongles[i].reserved = 0;
		i++;
	}
}

static int	dongle_state(t_sim *sim, int idx, long long now)
{
	t_dongle	*d;

	d = &sim->dongles[idx];
	if (!d->available)
		return (0);
	if (now < d->cooldown_until)
		return (1);
	return (2);
}

static t_pair_state	pair_state(t_sim *sim, int a, int b, long long now)
{
	int	sa;
	int	sb;

	if (a == b)
		return (PS_BLOCKED);
	sa = dongle_state(sim, a, now);
	sb = dongle_state(sim, b, now);
	if (sa == 2 && sb == 2)
	{
		if (sim->dongles[a].reserved || sim->dongles[b].reserved)
			return (PS_BLOCKED);
		return (PS_READY);
	}
	if (sa != 0 && sb != 0)
		return (PS_COOLING);
	return (PS_BLOCKED);
}

static bool	try_grant(t_sim *sim, t_request *req, long long now)
{
	t_coder		*coder;
	int			a;
	int			b;
	t_pair_state	st;

	coder = &sim->coders[req->coder_id - 1];
	a = coder->left;
	b = coder->right;
	st = pair_state(sim, a, b, now);
	if (st == PS_COOLING)
	{
		sim->dongles[a].reserved = 1;
		sim->dongles[b].reserved = 1;
	}
	if (st != PS_READY)
		return (false);
	mark_taken(sim, a, coder->id);
	mark_taken(sim, b, coder->id);
	coder->grant = 1;
	pthread_cond_signal(&coder->grant_cond);
	return (true);
}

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
