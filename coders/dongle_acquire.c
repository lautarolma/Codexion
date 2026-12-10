/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_acquire.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 14:30:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/08 14:30:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle.h"
#include "aux_time.h"
#include "log.h"
#include "scheduler.h"
#include <stddef.h>

static bool	sim_is_stop(t_sim *sim)
{
	int	stop;

	pthread_mutex_lock(&sim->state_mutex);
	stop = sim->stop;
	pthread_mutex_unlock(&sim->state_mutex);
	return (stop != 0);
}

static void	enqueue_waiter(t_sim *sim, t_dongle *d, t_coder *coder, int *enq)
{
	t_waiter	waiter;
	long long	start;

	if (*enq)
		return ;
	pthread_mutex_lock(&sim->state_mutex);
	waiter.coder_id = coder->id;
	waiter.seq = sim->next_seq++;
	start = coder->last_compile_start;
	if (start == 0)
		start = sim->start_ms;
	waiter.deadline = start + sim->args.t_burnout;
	pthread_mutex_unlock(&sim->state_mutex);
	if (!sched_push(sim, &d->waiters, &waiter))
	{
		*enq = -1;
		return ;
	}
	*enq = 1;
}

static bool	wait_cooldown(t_dongle *d, long long now)
{
	struct timespec	ts;

	if (now >= d->cooldown_until)
		return (true);
	aux_ms_to_ts(d->cooldown_until, &ts);
	pthread_cond_timedwait(&d->cond, &d->mutex, &ts);
	return (false);
}

static bool	take_dongle(t_sim *sim, t_dongle *d, t_coder *coder)
{
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		pthread_mutex_unlock(&d->mutex);
		return (false);
	}
	d->available = 0;
	d->holder = coder->id;
	sched_pop(sim, &d->waiters, NULL);
	pthread_mutex_unlock(&sim->state_mutex);
	pthread_mutex_unlock(&d->mutex);
	log_state(sim, coder->id, LOG_TAKEN);
	return (true);
}

bool	dongle_acquire(t_sim *sim, t_dongle *d, t_coder *coder)
{
	t_waiter	*head;
	int			enq;

	enq = 0;
	pthread_mutex_lock(&d->mutex);
	while (!sim_is_stop(sim) && enq >= 0)
	{
		enqueue_waiter(sim, d, coder, &enq);
		if (enq < 0)
			break ;
		head = sched_peek(&d->waiters);
		if (head && head->coder_id == coder->id && d->available)
		{
			if (wait_cooldown(d, aux_now_ms()))
				return (take_dongle(sim, d, coder));
		}
		else
			pthread_cond_wait(&d->cond, &d->mutex);
	}
	pthread_mutex_unlock(&d->mutex);
	return (false);
}
