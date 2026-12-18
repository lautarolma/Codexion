/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sim.h                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: laviles <laviles@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 03:08:53 by laviles           #+#    #+#             */
/*   Updated: 2026/12/07 03:08:53 by laviles          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SIM_H
# define SIM_H

# include <pthread.h>

typedef enum e_sched
{
	FIFO,
	EDF
}	t_sched;

typedef enum e_state
{
	ST_TAKING,
	ST_COMPILING,
	ST_DEBUGGING,
	ST_REFACTORING
}	t_state;

typedef struct s_request
{
	int			coder_id;
	long long	deadline;
	long long	seq;
}	t_request;

typedef struct s_heap
{
	t_request	*items;
	int			size;
	int			cap;
}	t_heap;

typedef struct s_dongle
{
	int				id;
	pthread_mutex_t	mutex;
	int				available;
	int				holder;
	int				reserved;
	long long		cooldown_until;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	int				left;
	int				right;
	long long		last_compile_start;
	int				compiles_done;
	int				grant;
	pthread_cond_t	grant_cond;
	t_state			state;
	struct s_sim	*sim;
}	t_coder;

typedef struct s_args
{
	int			n_coders;
	long long	t_burnout;
	long long	t_compile;
	long long	t_debug;
	long long	t_refactor;
	int			compiles_required;
	long long	cooldown;
	t_sched		scheduler;
}	t_args;

typedef struct s_sim
{
	t_args			args;
	t_coder			*coders;
	int				coders_ready;
	t_dongle		*dongles;
	int				dongles_ready;
	t_request		*request_pool;
	t_request		*deferred;
	t_heap			requests;
	long long		start_ms;
	int				stop;
	int				log_closed;
	long long		next_seq;
	pthread_mutex_t	state_mutex;
	pthread_cond_t	state_cond;
	pthread_cond_t	dispatch_cond;
	pthread_t		monitor;
	int				monitor_started;
	pthread_t		dispatcher;
	int				dispatcher_started;
	pthread_mutex_t	log_mutex;
}	t_sim;

int		sim_init(t_sim *sim, t_args *args);
void	sim_destroy(t_sim *sim);

#endif
