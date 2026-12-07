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

int	aux_fmt_ll(char *buf, long long n)
{
	char				tmp[24];
	int					len;
	int					t;
	unsigned long long	u;
	int					neg;

	len = 0;
	t = 0;
	neg = 0;
	if (n < 0)
	{
		neg = 1;
		u = (unsigned long long)(-(n + 1)) + 1;
	}
	else
		u = (unsigned long long)n;
	if (u == 0)
		tmp[t++] = '0';
	while (u > 0)
	{
		tmp[t++] = (char)('0' + (u % 10));
		u /= 10;
	}
	if (neg)
		buf[len++] = '-';
	while (t > 0)
		buf[len++] = tmp[--t];
	return (len);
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
