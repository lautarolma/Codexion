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

static int	aux_count_digits(unsigned long long value)
{
	int		len;

	len = 1;
	while (value >= 10)
	{
		value /= 10;
		len++;
	}
	return (len);
}

static void	aux_write_digits(char *buf, unsigned long long value, int len)
{
	while (len > 0)
	{
		len--;
		buf[len] = (char)('0' + (value % 10));
		value /= 10;
	}
}

int	aux_fmt_ll(char *buf, long long n)
{
	unsigned long long	value;
	int					len;

	if (n < 0)
	{
		buf[0] = '-';
		value = (unsigned long long)(-(n + 1)) + 1;
		len = aux_count_digits(value);
		aux_write_digits(buf + 1, value, len);
		return (len + 1);
	}
	value = (unsigned long long)n;
	len = aux_count_digits(value);
	aux_write_digits(buf, value, len);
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
