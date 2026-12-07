/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:36:29 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:36:29 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "parse.h"
#include "aux_parse.h"
#include <string.h>
#include <unistd.h>

static int	put_err(const char *msg)
{
	int	len;
	int	off;
	int	ret;

	len = (int)strlen(msg);
	off = 0;
	while (off < len)
	{
		ret = (int)write(2, msg + off, (size_t)(len - off));
		if (ret <= 0)
			break ;
		off += ret;
	}
	return (-1);
}

static int	parse_sched(const char *s, t_sched *out)
{
	if (strcmp(s, "fifo") == 0)
		*out = FIFO;
	else if (strcmp(s, "edf") == 0)
		*out = EDF;
	else
		return (put_err("Error: scheduler must be 'fifo' or 'edf'\n"));
	return (0);
}

static int	fill_args(char **argv, t_args *args)
{
	int	v[7];
	int	i;

	i = 0;
	while (i < 7)
	{
		if (!aux_parse_int(argv[i + 1], &v[i]))
			return (put_err("Error: invalid numeric argument\n"));
		i++;
	}
	args->n_coders = v[0];
	args->t_burnout = v[1];
	args->t_compile = v[2];
	args->t_debug = v[3];
	args->t_refactor = v[4];
	args->compiles_required = v[5];
	args->cooldown = v[6];
	return (parse_sched(argv[8], &args->scheduler));
}

static int	validate_args(t_args *args)
{
	if (args->n_coders < 1)
		return (put_err("Error: number_of_coders must be >= 1\n"));
	if (args->compiles_required < 0)
		return (put_err("Error: compiles_required must be >= 0\n"));
	if (args->t_burnout < 0 || args->t_compile < 0 || args->t_debug < 0
		|| args->t_refactor < 0 || args->cooldown < 0)
		return (put_err("Error: times must be >= 0\n"));
	return (0);
}

int	parse_args(int argc, char **argv, t_args *args)
{
	if (argc != 9)
		return (put_err("Error: expected 8 arguments\n"));
	if (fill_args(argv, args) != 0)
		return (-1);
	return (validate_args(args));
}
