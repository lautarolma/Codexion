/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "sim.h"
#include "parse.h"
#include "monitor.h"
#include "dispatcher.h"
#include "aux_time.h"
#include "main_internal.h"
#include <stddef.h>
#include <unistd.h>

int	put_err(const char *msg)
{
	int	len;
	int	off;
	int	ret;

	len = 0;
	while (msg[len])
		len++;
	off = 0;
	while (off < len)
	{
		ret = (int)write(2, msg + off, (size_t)(len - off));
		if (ret <= 0)
			return (1);
		off += ret;
	}
	return (1);
}

int	stop_sim(t_sim *sim)
{
	pthread_mutex_lock(&sim->state_mutex);
	sim->stop = 1;
	pthread_cond_broadcast(&sim->state_cond);
	dispatcher_wake_all(sim);
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

static int	fail_dispatcher(t_sim *sim)
{
	stop_sim(sim);
	pthread_join(sim->monitor, NULL);
	sim_destroy(sim);
	return (1);
}

static int	abort_run(t_sim *sim)
{
	stop_sim(sim);
	pthread_join(sim->monitor, NULL);
	pthread_join(sim->dispatcher, NULL);
	sim_destroy(sim);
	return (1);
}

int	main(int argc, char **argv)
{
	t_sim	sim;
	t_args	args;

	if (parse_args(argc, argv, &args) != 0)
		return (1);
	if (args.compiles_required == 0)
		return (0);
	if (sim_init(&sim, &args) != 0)
		return (1);
	sim.start_ms = aux_now_ms();
	if (start_monitor(&sim) != 0)
		return (sim_destroy(&sim), 1);
	if (start_dispatcher(&sim) != 0)
		return (fail_dispatcher(&sim), 1);
	if (start_coders(&sim) != 0)
		return (abort_run(&sim), 1);
	pthread_join(sim.monitor, NULL);
	pthread_join(sim.dispatcher, NULL);
	join_coders(&sim);
	sim_destroy(&sim);
	return (0);
}
