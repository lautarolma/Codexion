/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 14:30:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/08 14:30:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle.h"
#include "aux_time.h"
#include <stddef.h>

bool	dongle_init(t_dongle *d, int id, t_waiter *slice, int cap)
{
	d->id = id;
	d->available = 1;
	d->holder = -1;
	d->cooldown_until = 0;
	d->waiters.items = slice;
	d->waiters.size = 0;
	d->waiters.cap = cap;
	if (pthread_mutex_init(&d->mutex, NULL) != 0)
		return (false);
	if (pthread_cond_init(&d->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&d->mutex);
		return (false);
	}
	return (true);
}

void	dongle_destroy(t_dongle *d)
{
	pthread_cond_destroy(&d->cond);
	pthread_mutex_destroy(&d->mutex);
}

void	dongle_release(t_sim *sim, t_dongle *d)
{
	long long	now;

	now = aux_now_ms();
	pthread_mutex_lock(&d->mutex);
	d->available = 1;
	d->holder = -1;
	d->cooldown_until = now + sim->args.cooldown;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mutex);
}
