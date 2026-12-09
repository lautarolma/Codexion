/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_pair.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 14:30:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/08 14:30:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dongle.h"

static bool	acquire_one(t_sim *sim, t_coder *coder, int idx)
{
	if (idx < 0 || idx >= sim->args.n_coders)
		return (false);
	return (dongle_acquire(sim, &sim->dongles[idx], coder));
}

static void	release_one(t_sim *sim, int idx)
{
	if (idx < 0 || idx >= sim->args.n_coders)
		return ;
	dongle_release(sim, &sim->dongles[idx]);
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

/*
 * Acquire dongles in ascending index order, regardless of their left/right
 * assignment. A consistent global order prevents circular wait and deadlock.
 */
bool	dongle_acquire_pair(t_sim *sim, t_coder *coder)
{
	int	first;
	int	second;

	pick_order(coder, &first, &second);
	if (!acquire_one(sim, coder, first))
		return (false);
	if (second == first)
	{
		pthread_mutex_lock(&sim->state_mutex);
		while (!sim->stop)
			pthread_cond_wait(&sim->state_cond, &sim->state_mutex);
		pthread_mutex_unlock(&sim->state_mutex);
		release_one(sim, first);
		return (false);
	}
	if (!acquire_one(sim, coder, second))
	{
		release_one(sim, first);
		return (false);
	}
	return (true);
}

void	dongle_release_pair(t_sim *sim, t_coder *coder)
{
	int	first;
	int	second;

	pick_order(coder, &first, &second);
	release_one(sim, second);
	release_one(sim, first);
}
