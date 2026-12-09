/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:08:53 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "log.h"
#include "aux_fmt.h"
#include "aux_time.h"
#include <unistd.h>

static const char	*event_str(t_logevent event)
{
	if (event == LOG_TAKEN)
		return ("has taken a dongle");
	if (event == LOG_COMPILING)
		return ("is compiling");
	if (event == LOG_DEBUGGING)
		return ("is debugging");
	if (event == LOG_REFACTORING)
		return ("is refactoring");
	return ("burned out");
}

static void	put_all(char *buf, int len)
{
	int	off;
	int	result;

	off = 0;
	while (off < len)
	{
		result = (int)write(1, buf + off, (size_t)(len - off));
		if (result <= 0)
			return ;
		off += result;
	}
}

static bool	should_print(t_sim *sim, t_logevent event)
{
	bool	stop;

	pthread_mutex_lock(&sim->state_mutex);
	stop = (sim->stop != 0);
	pthread_mutex_unlock(&sim->state_mutex);
	if (!stop)
		return (true);
	return (event == LOG_BURNED);
}

void	log_state(t_sim *sim, int coder_id, t_logevent event)
{
	char		buf[128];
	long long	ts;
	int			len;

	if (!should_print(sim, event))
		return ;
	ts = aux_now_ms() - sim->start_ms;
	if (ts < 0)
		ts = 0;
	pthread_mutex_lock(&sim->log_mutex);
	len = aux_fmt_ll(buf, ts);
	buf[len++] = ' ';
	len += aux_fmt_int(buf + len, coder_id);
	buf[len++] = ' ';
	len += aux_fmt_str(buf + len, event_str(event));
	buf[len++] = '\n';
	put_all(buf, len);
	pthread_mutex_unlock(&sim->log_mutex);
}
