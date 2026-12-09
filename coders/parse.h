/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:36:29 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:36:29 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PARSE_H
# define PARSE_H

# include "sim.h"

/*
** Returns 0 on success, -1 on error.
*/
int	parse_args(int argc, char **argv, t_args *args);

#endif
