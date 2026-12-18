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

bool	dongle_init(t_dongle *d, int id)
{
	d->id = id;
	d->available = 1;
	d->holder = -1;
	d->reserved = 0;
	d->cooldown_until = 0;
	if (pthread_mutex_init(&d->mutex, NULL) != 0)
		return (false);
	return (true);
}

void	dongle_destroy(t_dongle *d)
{
	pthread_mutex_destroy(&d->mutex);
}

static void	pick_order(t_coder *coder, int *first, int *second)
{
	*first = coder->left;
	*second = coder->right;
	if (*second < *first)
	{
		*first = coder->right;
		*second = coder->left;
	}
}

static void	release_locked(t_dongle *d, long long until)
{
	pthread_mutex_lock(&d->mutex);
	d->available = 1;
	d->holder = -1;
	d->cooldown_until = until;
	pthread_mutex_unlock(&d->mutex);
}

void	dongle_release_pair(t_sim *sim, t_coder *coder, bool apply_cooldown)
{
	int			first;
	int			second;
	long long	now;
	long long	until;

	pick_order(coder, &first, &second);
	now = aux_now_ms();
	until = now;
	if (apply_cooldown)
		until = now + sim->args.cooldown;
	pthread_mutex_lock(&sim->state_mutex);
	release_locked(&sim->dongles[first], until);
	if (second != first)
		release_locked(&sim->dongles[second], until);
	pthread_cond_broadcast(&sim->dispatch_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}
