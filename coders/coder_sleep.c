/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_sleep.c                                      :+:      :+:    :+:   */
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
#include <unistd.h>

void	coder_sleep(t_sim *sim, long long target_ms)
{
	long long	now;
	long long	remaining;

	while (!coder_should_stop(sim))
	{
		now = aux_now_ms();
		if (now >= target_ms)
			return ;
		remaining = target_ms - now;
		if (remaining > 50)
			remaining = 50;
		usleep((useconds_t)(remaining * 1000));
	}
}

void	coder_sleep_phase(t_sim *sim, t_coder *coder, long long ms,
		t_state state)
{
	t_logevent	ev;

	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return ;
	}
	coder->state = state;
	pthread_mutex_unlock(&sim->state_mutex);
	ev = LOG_DEBUGGING;
	if (state == ST_REFACTORING)
		ev = LOG_REFACTORING;
	log_state(sim, coder->id, ev);
	coder_sleep(sim, aux_now_ms() + ms);
}
