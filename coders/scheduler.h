/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:45:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 17:45:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SCHEDULER_H
# define SCHEDULER_H

# include <stdbool.h>
# include "sim.h"

/*
** Returns true on success, false on failure or empty heap.
*/
bool		sched_push(t_sim *sim, t_heap *heap, t_waiter *waiter);
bool		sched_pop(t_sim *sim, t_heap *heap, t_waiter *out);
t_waiter	*sched_peek(t_heap *heap);

#endif
