/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 14:30:00 by laviles           #+#    #+#             */
/*   Updated: 2026/12/08 14:30:00 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef DONGLE_H
# define DONGLE_H

# include <stdbool.h>
# include "sim.h"

/*
** Returns true on success, false on failure.
** Note: pthread_* return 0 on success; these functions do not.
*/
bool	dongle_init(t_dongle *d, int id, t_waiter *slice, int cap);
void	dongle_destroy(t_dongle *d);
/* Internal enq state: 0 = not queued, 1 = queued, -1 = enqueue failed. */
bool	dongle_acquire(t_sim *sim, t_dongle *d, t_coder *coder);
void	dongle_release(t_sim *sim, t_dongle *d);
bool	dongle_acquire_pair(t_sim *sim, t_coder *coder);
void	dongle_release_pair(t_sim *sim, t_coder *coder);

#endif
