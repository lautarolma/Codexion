/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log_internal.h                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOG_INTERNAL_H
# define LOG_INTERNAL_H

# include <stdbool.h>
# include "log.h"

void	put_all(const char *buf, int len);
int		log_format_ts(long long ts, int coder_id, t_logevent event,
			char *buf);
int		log_format_line(t_sim *sim, int coder_id, t_logevent event,
			char *buf);
bool	log_is_open(t_sim *sim);

#endif
