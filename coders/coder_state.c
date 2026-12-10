/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_state.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coder.h"
#include "aux_time.h"
#include "log.h"
#include <stddef.h>

bool	coder_should_stop(t_sim *sim)
{
	bool	stop;

	pthread_mutex_lock(&sim->state_mutex);
	stop = (sim->stop != 0);
	pthread_mutex_unlock(&sim->state_mutex);
	return (stop);
}

static bool	all_done(t_sim *sim)
{
	int	i;
	int	need;

	need = sim->args.compiles_required;
	if (need <= 0)
		return (need == 0);
	i = 0;
	while (i < sim->args.n_coders)
	{
		if (sim->coders[i].compiles_done < need)
			return (false);
		i++;
	}
	return (true);
}

bool	coder_begin_compile(t_sim *sim, t_coder *coder)
{
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return (false);
	}
	coder->last_compile_start = aux_now_ms();
	coder->state = ST_COMPILING;
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
	log_state(sim, coder->id, LOG_COMPILING);
	return (true);
}

static void	wake_dongles(t_sim *sim)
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

void	coder_finish_compile(t_sim *sim, t_coder *coder)
{
	int	stop_now;

	stop_now = 0;
	pthread_mutex_lock(&sim->state_mutex);
	coder->compiles_done++;
	if (sim->args.compiles_required > 0 && all_done(sim))
	{
		sim->stop = 1;
		stop_now = 1;
	}
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
	if (stop_now)
		wake_dongles(sim);
}
