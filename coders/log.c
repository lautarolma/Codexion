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
#include "aux_time.h"
#include "aux_fmt.h"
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

static void	put_all(const char *buf, int len)
{
	int	written;
	int	ret;

	written = 0;
	while (written < len)
	{
		ret = (int)write(1, buf + written, (size_t)(len - written));
		if (ret <= 0)
			return ;
		written += ret;
	}
}

static void	log_write_line(t_sim *sim, int coder_id, t_logevent event)
{
	char		buf[128];
	long long	ts;
	int			len;

	ts = aux_now_ms() - sim->start_ms;
	if (ts < 0)
		ts = 0;
	len = aux_fmt_ll(buf, ts);
	buf[len++] = ' ';
	len += aux_fmt_int(buf + len, coder_id);
	buf[len++] = ' ';
	len += aux_fmt_str(buf + len, event_str(event));
	buf[len++] = '\n';
	put_all(buf, len);
}

void	log_state(t_sim *sim, int coder_id, t_logevent event)
{
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return ;
	}
	pthread_mutex_lock(&sim->log_mutex);
	log_write_line(sim, coder_id, event);
	pthread_mutex_unlock(&sim->log_mutex);
	pthread_mutex_unlock(&sim->state_mutex);
}

void	log_burned(t_sim *sim, int coder_id)
{
	sim->stop = 1;
	pthread_mutex_lock(&sim->log_mutex);
	log_write_line(sim, coder_id, LOG_BURNED);
	pthread_mutex_unlock(&sim->log_mutex);
}
