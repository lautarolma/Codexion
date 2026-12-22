/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dispatcher_grant.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dispatcher.h"
#include <stdio.h>

void	clear_reserved(t_sim *sim)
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

static void	mark_taken(t_sim *sim, int idx, int holder)
{
	t_dongle	*d;

	d = &sim->dongles[idx];
	pthread_mutex_lock(&d->mutex);
	d->available = 0;
	d->holder = holder;
	pthread_mutex_unlock(&d->mutex);
}

bool	try_grant(t_sim *sim, t_request *req, long long now)
{
	t_coder			*coder;
	int				a;
	int				b;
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
	fprintf(stderr, "GRANT t=%lld id=%d seq=%lld deadline=%lld sched=%d\n",
		now, coder->id, req->seq, req->deadline, sim->args.scheduler);
	mark_taken(sim, a, coder->id);
	mark_taken(sim, b, coder->id);
	coder->grant = 1;
	pthread_cond_signal(&coder->grant_cond);
	return (true);
}
