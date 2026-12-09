/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sched_heap.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:45:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 17:45:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SCHED_HEAP_H
# define SCHED_HEAP_H

# include "sim.h"

void	sched_up(t_sim *sim, t_heap *heap, int i);
void	sched_down(t_sim *sim, t_heap *heap, int i);

#endif
