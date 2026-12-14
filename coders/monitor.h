/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/09 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MONITOR_H
# define MONITOR_H

# include "sim.h"

void	*monitor_routine(void *arg);
void	monitor_wake_dongles(t_sim *sim);
int		monitor_all_done(t_sim *sim);
/*
 * Stores the earliest deadline among coders that still need monitoring in
 * deadline. Returns 1 if at least one such coder was found, or 0 otherwise.
 */
int		monitor_next_deadline(t_sim *sim, long long *deadline);
int		monitor_check_burnout(t_sim *sim, long long now, int *victim);

#endif
