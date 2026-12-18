/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:45:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 17:45:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "scheduler.h"
#include "sched_heap.h"
#include <stddef.h>

bool	sched_push(t_sim *sim, t_heap *heap, t_request *req)
{
	if (heap->size >= heap->cap)
		return (false);
	heap->items[heap->size] = *req;
	heap->size++;
	sched_up(sim, heap, heap->size - 1);
	return (true);
}

bool	sched_pop(t_sim *sim, t_heap *heap, t_request *out)
{
	if (heap->size == 0)
		return (false);
	if (out)
		*out = heap->items[0];
	heap->size--;
	if (heap->size > 0)
	{
		heap->items[0] = heap->items[heap->size];
		sched_down(sim, heap, 0);
	}
	return (true);
}

t_request	*sched_peek(t_heap *heap)
{
	if (heap->size == 0)
		return (NULL);
	return (&heap->items[0]);
}
