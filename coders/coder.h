/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODER_H
# define CODER_H

# include <stdbool.h>
# include "sim.h"

void		*coder_routine(void *arg);
bool		coder_should_stop(t_sim *sim);
long long	coder_begin_compile(t_sim *sim, t_coder *coder);
void		coder_finish_compile(t_sim *sim, t_coder *coder);
void		coder_sleep(t_sim *sim, long long target_ms);
void		coder_sleep_phase(t_sim *sim, t_coder *coder, long long ms,
				t_state state);

#endif
