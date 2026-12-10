/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "monitor.h"
#include <stddef.h>

void	monitor_wake_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->args.n_coders)
	{
		pthread_mutex_lock(&sim->dongles[i].mutex);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mutex);
		i++;
	}
}

int	monitor_all_done(t_sim *sim)
{
	int	i;
	int	need;

	need = sim->args.compiles_required;
	if (need < 0)
		return (0);
	if (need == 0)
		return (1);
	i = 0;
	while (i < sim->args.n_coders)
	{
		if (sim->coders[i].compiles_done < need)
			return (0);
		i++;
	}
	return (1);
}

static long long	deadline_of(t_sim *sim, t_coder *coder)
{
	long long	start;

	start = coder->last_compile_start;
	if (start == 0)
		start = sim->start_ms;
	return (start + sim->args.t_burnout);
}

int	monitor_next_deadline(t_sim *sim, long long *deadline)
{
	int			i;
	int			found;
	long long	dl;

	found = 0;
	i = 0;
	while (i < sim->args.n_coders)
	{
		if (sim->args.compiles_required <= 0
			|| sim->coders[i].compiles_done < sim->args.compiles_required)
		{
			dl = deadline_of(sim, &sim->coders[i]);
			if (!found || dl < *deadline)
			{
				*deadline = dl;
				found = 1;
			}
		}
		i++;
	}
	return (found);
}

int	monitor_check_burnout(t_sim *sim, long long now, int *victim)
{
	int			i;
	long long	dl;

	i = 0;
	while (i < sim->args.n_coders)
	{
		if (sim->args.compiles_required <= 0
			|| sim->coders[i].compiles_done < sim->args.compiles_required)
		{
			dl = deadline_of(sim, &sim->coders[i]);
			if (now >= dl)
			{
				*victim = sim->coders[i].id;
				return (1);
			}
		}
		i++;
	}
	return (0);
}
