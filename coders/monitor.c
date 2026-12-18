/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "monitor.h"
#include "dispatcher.h"
#include "aux_time.h"
#include "log.h"
#include <errno.h>
#include <stddef.h>

static void	handle_burnout(t_sim *sim, int victim)
{
	long long	now;

	now = aux_now_ms();
	sim->stop = 1;
	pthread_cond_broadcast(&sim->state_cond);
	dispatcher_wake_all(sim);
	pthread_mutex_unlock(&sim->state_mutex);
	log_burned(sim, victim, now);
}

static void	wait_deadline(t_sim *sim, long long deadline)
{
	struct timespec	ts;
	int				rc;

	aux_ms_to_ts(deadline, &ts);
	rc = pthread_cond_timedwait(&sim->state_cond,
			&sim->state_mutex, &ts);
	if (rc != 0 && rc != ETIMEDOUT)
		sim->stop = 1;
}

void	*monitor_routine(void *arg)
{
	t_sim		*sim;
	long long	deadline;
	int			victim;

	sim = (t_sim *)arg;
	pthread_mutex_lock(&sim->state_mutex);
	while (!sim->stop)
	{
		if (monitor_all_done(sim))
			sim->stop = 1;
		else if (monitor_check_burnout(sim, aux_now_ms(), &victim))
			return (handle_burnout(sim, victim), NULL);
		else if (!monitor_next_deadline(sim, &deadline))
			sim->stop = 1;
		else
			wait_deadline(sim, deadline);
	}
	pthread_cond_broadcast(&sim->state_cond);
	dispatcher_wake_all(sim);
	pthread_mutex_unlock(&sim->state_mutex);
	return (NULL);
}
