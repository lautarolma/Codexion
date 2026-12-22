/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_internal.h                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 00:00:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/22 00:00:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MAIN_INTERNAL_H
# define MAIN_INTERNAL_H

# include "sim.h"

int		put_err(const char *msg);
int		stop_sim(t_sim *sim);
int		start_monitor(t_sim *sim);
int		start_dispatcher(t_sim *sim);
int		start_coders(t_sim *sim);
void	join_coders(t_sim *sim);

#endif
