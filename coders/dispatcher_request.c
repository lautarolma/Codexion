/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dispatcher_request.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "dispatcher.h"
#include "scheduler.h"

static void	fill_request(t_sim *sim, t_coder *coder, t_request *req)
{
	long long	start;

	req->coder_id = coder->id;
	req->seq = sim->next_seq++;
	start = coder->last_compile_start;
	if (start == 0)
		start = sim->start_ms;
	req->deadline = start + sim->args.t_burnout;
}

static bool	wait_grant_locked(t_sim *sim, t_coder *coder)
{
	t_request	req;

	fill_request(sim, coder, &req);
	if (!sched_push(sim, &sim->requests, &req))
		return (false);
	pthread_cond_broadcast(&sim->dispatch_cond);
	while (!coder->grant && !sim->stop)
		pthread_cond_wait(&coder->grant_cond, &sim->state_mutex);
	return (coder->grant != 0);
}

bool	request_wait_grant(t_sim *sim, t_coder *coder)
{
	bool	ok;

	pthread_mutex_lock(&sim->state_mutex);
	coder->grant = 0;
	if (sim->stop)
		ok = false;
	else
		ok = wait_grant_locked(sim, coder);
	pthread_mutex_unlock(&sim->state_mutex);
	return (ok);
}
