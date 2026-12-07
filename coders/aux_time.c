/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   aux_time.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:08:53 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "aux_time.h"
# include <unistd.h>

# define AUX_SLEEP_CHUNK_MS 50

long long	aux_now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_REALTIME, &ts);
	return ((long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

void	aux_ms_to_ts(long long ms, struct timespec *ts)
{
	if (ms < 0)
		ms = 0;
	ts->tv_sec = (time_t)(ms / 1000);
	ts->tv_nsec = (long)((ms % 1000) * 1000000);
}

void	aux_sleep_until(long long target_ms)
{
	long long	now;
	long long	remaining;

	while (1)
	{
		now = aux_now_ms();
		if (now >= target_ms)
			return ;
		remaining = target_ms - now;
		if (remaining > AUX_SLEEP_CHUNK_MS)
			remaining = AUX_SLEEP_CHUNK_MS;
		usleep((useconds_t)(remaining * 1000));
	}
}
