/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coder.h"
#include "dispatcher.h"
#include "dongle.h"
#include "log.h"

static bool	run_compile(t_sim *sim, t_coder *coder)
{
	if (!request_wait_grant(sim, coder))
		return (false);
	if (coder_should_stop(sim))
	{
		dongle_release_pair(sim, coder, false);
		return (false);
	}
	log_state(sim, coder->id, LOG_TAKEN);
	log_state(sim, coder->id, LOG_TAKEN);
	if (!coder_begin_compile(sim, coder))
	{
		dongle_release_pair(sim, coder, false);
		return (false);
	}
	coder_sleep(sim, coder->last_compile_start + sim->args.t_compile);
	dongle_release_pair(sim, coder, true);
	coder_finish_compile(sim, coder);
	return (true);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	while (!coder_should_stop(sim))
	{
		if (!run_compile(sim, coder))
			break ;
		if (coder_should_stop(sim))
			break ;
		coder_sleep_phase(sim, coder, sim->args.t_debug, ST_DEBUGGING);
		if (coder_should_stop(sim))
			break ;
		coder_sleep_phase(sim, coder, sim->args.t_refactor, ST_REFACTORING);
	}
	return (NULL);
}
