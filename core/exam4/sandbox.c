/* ************************************************************************** */
/*                                                                            */
/*   sandbox.c - Execute a function safely inside a forked child process      */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     fork, waitpid, exit, alarm, sigaction, kill, printf, strsignal, errno, */
/*     sigaddset, sigemptyset, sigfillset, sigdelset, sigismember             */
/*                                                                            */
/*   Why the timeout MUST run in the parent (not in the child):               */
/*     If alarm(timeout) were set in the child:                               */
/*       1. f() could ignore/block SIGALRM or call alarm(0) to hang forever.  */
/*       2. f() calling raise(SIGALRM) would be misreported as a timeout.     */
/*     Instead, the parent installs a SIGALRM handler with sigaction() and    */
/*     NO SA_RESTART flag, calls alarm(timeout), and blocks in waitpid().     */
/*     When the timer expires, waitpid() is interrupted and returns -1 with   */
/*     errno == EINTR and g_timed_out == 1. The parent then kills the child   */
/*     with SIGKILL (which cannot be caught or ignored) and reaps it.         */
/*                                                                            */
/*   Why WUNTRACED is passed to waitpid():                                    */
/*     The subject considers a function bad if it is "terminated or stopped   */
/*     by a signal". Without WUNTRACED, raise(SIGSTOP) would make waitpid()   */
/*     wait forever instead of reporting the stop and killing the child.      */
/*                                                                            */
/* ************************************************************************** */

#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <stdlib.h>

/*
** Set to 1 by alarm_handler() when our parent timeout fires.
** `volatile sig_atomic_t` guarantees safe reads/writes across a signal
** handler and main execution without compiler reordering or tearing.
*/
static volatile sig_atomic_t	g_timed_out = 0;

static void	alarm_handler(int sig)
{
	(void)sig;
	g_timed_out = 1;
}

/*
** Forcefully terminates `pid` and reaps it so neither a stopped process
** nor a zombie is left behind.
*/
static void	kill_and_reap(pid_t pid)
{
	kill(pid, SIGKILL);
	while (waitpid(pid, NULL, 0) < 0 && errno == EINTR)
		;
}

/*
** Cancels any pending parent alarm and restores the previous SIGALRM action.
*/
static void	restore_alarm(struct sigaction *old_sa)
{
	alarm(0);
	sigaction(SIGALRM, old_sa, NULL);
}

/*
** Inspects `status` from waitpid() and prints the required message when
** `verbose` is true. Kills and reaps `pid` if it was stopped by a signal.
*/
static int	report_status(pid_t pid, int status, bool verbose)
{
	int	code;
	int	sig;

	if (WIFEXITED(status))
	{
		code = WEXITSTATUS(status);
		if (code == 0)
		{
			if (verbose)
				printf("Nice function!\n");
			return (1);
		}
		if (verbose)
			printf("Bad function: exited with code %d\n", code);
		return (0);
	}
	if (WIFSIGNALED(status))
	{
		sig = WTERMSIG(status);
		if (verbose)
			printf("Bad function: %s\n", strsignal(sig));
		return (0);
	}
	if (WIFSTOPPED(status))
	{
		sig = WSTOPSIG(status);
		kill_and_reap(pid);
		if (verbose)
			printf("Bad function: %s\n", strsignal(sig));
		return (0);
	}
	kill_and_reap(pid);
	return (0);
}

/*
** Runs `f()` in an isolated child process with a `timeout`-second limit.
**   - Returns  1 if `f()` exits with code 0 within the timeout.
**   - Returns  0 if `f()` exits non-zero, dies/stops from a signal, or
**                times out.
**   - Returns -1 if sandbox itself encounters an error.
**
** Note: Per POSIX, alarm(0) cancels an alarm rather than firing immediately,
** so `timeout == 0` runs with no timeout.
*/
int	sandbox(void (*f)(void), unsigned int timeout, bool verbose)
{
	pid_t				pid;
	int					status;
	struct sigaction	sa;
	struct sigaction	old_sa;

	if (!f)
		return (-1);
	/* Install SIGALRM handler BEFORE forking so there is no setup failure
	   after creating the child, and ensure SA_RESTART is NOT set so waitpid
	   returns EINTR when the alarm fires. */
	sa.sa_handler = alarm_handler;
	sa.sa_flags = 0;
	if (sigemptyset(&sa.sa_mask) < 0)
		return (-1);
	if (sigaction(SIGALRM, &sa, &old_sa) < 0)
		return (-1);
	g_timed_out = 0;
	pid = fork();
	if (pid < 0)
	{
		restore_alarm(&old_sa);
		return (-1);
	}
	if (pid == 0)
	{
		/* Restore the original SIGALRM disposition in the child so f()
		   sees the default/caller signal behavior instead of our handler. */
		sigaction(SIGALRM, &old_sa, NULL);
		f();
		exit(0);
	}
	if (timeout > 0)
		alarm(timeout);
	/* Wait until child exits, is terminated by a signal, OR is stopped. */
	while (waitpid(pid, &status, WUNTRACED) < 0)
	{
		if (errno == EINTR && g_timed_out)
		{
			restore_alarm(&old_sa);
			kill_and_reap(pid);
			if (verbose)
				printf("Bad function: timed out after %u seconds\n", timeout);
			return (0);
		}
		if (errno != EINTR)
		{
			restore_alarm(&old_sa);
			kill_and_reap(pid);
			return (-1);
		}
		/* Interrupted by an unrelated signal: keep waiting. */
	}
	restore_alarm(&old_sa);
	return (report_status(pid, status, verbose));
}

#ifdef TEST_MAIN
static void	nice_fn(void)
{
}

static void	segfault_fn(void)
{
	int	*p;

	p = NULL;
	*p = 123;
}

static void	infinite_loop_fn(void)
{
	while (1)
		;
}

static void	ignore_alrm_fn(void)
{
	signal(SIGALRM, SIG_IGN);
	while (1)
		;
}

static void	raise_alrm_fn(void)
{
	raise(SIGALRM);
}

static void	stop_fn(void)
{
	raise(SIGSTOP);
}

static void	exit_code_fn(void)
{
	exit(5);
}

int	main(void)
{
	printf("nice: %d\n", sandbox(nice_fn, 5, true));
	printf("segfault: %d\n", sandbox(segfault_fn, 5, true));
	printf("loop: %d\n", sandbox(infinite_loop_fn, 1, true));
	printf("ignore_alrm: %d\n", sandbox(ignore_alrm_fn, 1, true));
	printf("raise_alrm: %d\n", sandbox(raise_alrm_fn, 5, true));
	printf("stop: %d\n", sandbox(stop_fn, 5, true));
	printf("exit_code: %d\n", sandbox(exit_code_fn, 5, true));
	return (0);
}
#endif
