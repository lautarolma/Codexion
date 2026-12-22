/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.h                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:08:53 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOG_H
# define LOG_H

# include "sim.h"

typedef enum e_logevent
{
	LOG_TAKEN,
	LOG_COMPILING,
	LOG_DEBUGGING,
	LOG_REFACTORING,
	LOG_BURNED
}	t_logevent;

void	log_state(t_sim *sim, int coder_id, t_logevent event);
void	log_compile_start(t_sim *sim, int coder_id);
void	log_burned(t_sim *sim, int coder_id, long long now_ms);

#endif
