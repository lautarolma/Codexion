/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sched_heap.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 17:45:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 17:45:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "sched_heap.h"
#include <stdbool.h>

static void	sched_swap(t_request *a, t_request *b)
{
	t_request	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

static bool	sched_less(t_sim *sim, t_request *a, t_request *b)
{
	if (sim->args.scheduler == FIFO)
		return (a->seq < b->seq);
	if (a->deadline != b->deadline)
		return (a->deadline < b->deadline);
	return (a->coder_id < b->coder_id);
}

void	sched_up(t_sim *sim, t_heap *heap, int i)
{
	int	parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!sched_less(sim, &heap->items[i], &heap->items[parent]))
			break ;
		sched_swap(&heap->items[i], &heap->items[parent]);
		i = parent;
	}
}

void	sched_down(t_sim *sim, t_heap *heap, int i)
{
	int	left;
	int	right;
	int	smallest;

	while (1)
	{
		left = 2 * i + 1;
		right = left + 1;
		smallest = i;
		if (left < heap->size && sched_less(sim, &heap->items[left],
				&heap->items[smallest]))
			smallest = left;
		if (right < heap->size && sched_less(sim, &heap->items[right],
				&heap->items[smallest]))
			smallest = right;
		if (smallest == i)
			break ;
		sched_swap(&heap->items[i], &heap->items[smallest]);
		i = smallest;
	}
}
