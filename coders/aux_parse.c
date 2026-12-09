/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   aux_parse.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:36:29 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:36:29 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "aux_parse.h"
#include <limits.h>

static bool	is_space(char c)
{
	return (c == ' ' || (c >= '\t' && c <= '\r'));
}

static bool	aux_digits(const char *s, int *i, int *out)
{
	int	start;
	int	val;
	int	digit;

	start = *i;
	val = 0;
	while (s[*i] >= '0' && s[*i] <= '9')
	{
		digit = s[*i] - '0';
		if (val > (INT_MAX - digit) / 10)
			return (false);
		val = val * 10 + digit;
		(*i)++;
	}
	if (*i == start)
		return (false);
	*out = val;
	return (true);
}

bool	aux_parse_int(const char *s, int *out)
{
	int	i;

	i = 0;
	while (is_space(s[i]))
		i++;
	if (s[i] == '+')
		i++;
	if (!aux_digits(s, &i, out))
		return (false);
	if (s[i] != '\0')
		return (false);
	return (true);
}
