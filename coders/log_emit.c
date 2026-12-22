/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log_emit.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "log_internal.h"

void	log_state(t_sim *sim, int coder_id, t_logevent event)
{
	char	buf[128];
	int		len;

	if (!log_is_open(sim))
		return ;
	len = log_format_line(sim, coder_id, event, buf);
	pthread_mutex_lock(&sim->log_mutex);
	if (!sim->log_closed)
		put_all(buf, len);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	log_compile_start(t_sim *sim, int coder_id)
{
	char	buf[384];
	int		len;

	if (!log_is_open(sim))
		return ;
	len = log_format_line(sim, coder_id, LOG_TAKEN, buf);
	len += log_format_line(sim, coder_id, LOG_TAKEN, buf + len);
	len += log_format_line(sim, coder_id, LOG_COMPILING, buf + len);
	pthread_mutex_lock(&sim->log_mutex);
	if (!sim->log_closed)
		put_all(buf, len);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	log_burned(t_sim *sim, int coder_id, long long now_ms)
{
	char	buf[128];
	int		len;

	len = log_format_ts(now_ms - sim->start_ms, coder_id, LOG_BURNED, buf);
	pthread_mutex_lock(&sim->log_mutex);
	sim->log_closed = 1;
	put_all(buf, len);
	pthread_mutex_unlock(&sim->log_mutex);
}
