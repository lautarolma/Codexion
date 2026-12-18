/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dispatcher.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/18 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef DISPATCHER_H
# define DISPATCHER_H

# include <stdbool.h>
# include "sim.h"

void	*dispatcher_routine(void *arg);
/*
 * Wakes every coder waiting for a grant and the dispatcher itself.
 * Must be called with sim->state_mutex held.
 */
void	dispatcher_wake_all(t_sim *sim);
bool	request_wait_grant(t_sim *sim, t_coder *coder);

#endif
