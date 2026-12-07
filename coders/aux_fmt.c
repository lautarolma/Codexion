/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   aux_fmt.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:08:53 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "aux_fmt.h"

static int	aux_put_u(char *buf, unsigned long long u)
{
	char	tmp[24];
	int		len;
	int		t;

	len = 0;
	t = 0;
	if (u == 0)
		tmp[t++] = '0';
	while (u > 0)
	{
		tmp[t++] = (char)('0' + (u % 10));
		u /= 10;
	}
	while (t > 0)
		buf[len++] = tmp[--t];
	return (len);
}

int	aux_fmt_ll(char *buf, long long n)
{
	if (n < 0)
	{
		buf[0] = '-';
		return (1 + aux_put_u(buf + 1, (unsigned long long)(-(n + 1)) + 1));
	}
	return (aux_put_u(buf, (unsigned long long)n));
}

int	aux_fmt_int(char *buf, int n)
{
	return (aux_fmt_ll(buf, (long long)n));
}

int	aux_fmt_str(char *buf, const char *s)
{
	int	i;

	i = 0;
	while (s[i] != '\0')
	{
		buf[i] = s[i];
		i++;
	}
	return (i);
}
