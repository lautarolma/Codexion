/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   aux_parse.h                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:36:29 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:36:29 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef AUX_PARSE_H
# define AUX_PARSE_H

# include <stdbool.h>

/*
** Returns true when a valid integer was parsed into *out.
*/
bool	aux_parse_int(const char *s, int *out);

#endif
