/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "log_internal.h"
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

void	put_all(const char *buf, int len)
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

int	log_format_ts(long long ts, int coder_id, t_logevent event, char *buf)
{
	int	len;

	if (ts < 0)
		ts = 0;
	len = aux_fmt_ll(buf, ts);
	buf[len++] = ' ';
	len += aux_fmt_int(buf + len, coder_id);
	buf[len++] = ' ';
	len += aux_fmt_str(buf + len, event_str(event));
	buf[len++] = '\n';
	return (len);
}

int	log_format_line(t_sim *sim, int coder_id, t_logevent event, char *buf)
{
	long long	ts;

	ts = aux_now_ms() - sim->start_ms;
	return (log_format_ts(ts, coder_id, event, buf));
}

bool	log_is_open(t_sim *sim)
{
	bool	open;

	pthread_mutex_lock(&sim->state_mutex);
	open = (sim->stop == 0);
	pthread_mutex_unlock(&sim->state_mutex);
	return (open);
}
