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
bool	dongle_init(t_dongle *d, int id);
void	dongle_destroy(t_dongle *d);
/*
** Releases coder's pair. Cooldown is applied only when apply_cooldown is true,
** i.e. after a real compile release; abort/stop paths release without cooldown.
*/
void	dongle_release_pair(t_sim *sim, t_coder *coder, bool apply_cooldown);

#endif
