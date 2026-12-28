/* ************************************************************************** */
/*                                                                            */
/*   picoshell.c - Execute a pipeline of commands                             */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     close, fork, wait, exit, execvp, dup2, pipe                            */
/*                                                                            */
/*   How the pipeline works:                                                  */
/*     cmds = { cmd0, cmd1, ..., cmd(n-1), NULL }                             */
/*     We loop through each command, carrying forward `prev_fd`: the read end */
/*     of the pipe created for the PREVIOUS command (or -1 if there is none). */
/*     For every command except the last, we create a new pipe `pipefd`:      */
/*       - child redirects stdin  <- prev_fd   (if prev_fd != -1)             */
/*       - child redirects stdout -> pipefd[1] (if not last command)          */
/*       - parent closes prev_fd (it is done with it), closes pipefd[1] (so   */
/*         the next command gets EOF when this command finishes), and saves   */
/*         prev_fd = pipefd[0] for the next iteration.                        */
/*                                                                            */
/*     All commands are forked BEFORE waiting so they run concurrently.       */
/*     Waiting sequentially would deadlock whenever a command writes more     */
/*     than the kernel pipe buffer (~64 KiB).                                 */
/*                                                                            */
/*     Return value semantics:                                                */
/*       - Returns 1 if picoshell itself hits an error (NULL cmds, pipe/fork/ */
/*         wait failure), closing all open fds and reaping already-forked     */
/*         children so no fds or zombie processes leak.                       */
/*       - Returns 0 once all children have been waited for, regardless of    */
/*         their exit codes or signals (e.g. `echo hi | grep xyz` exiting 1   */
/*         or `yes | head -n 1` receiving SIGPIPE are normal shell outcomes). */
/*                                                                            */
/* ************************************************************************** */

#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

/*
** Closes `fd` if it is a valid open descriptor (>= 0).
*/
static void	close_if_open(int fd)
{
	if (fd >= 0)
		close(fd);
}

/*
** Reaps `count` already-forked child processes.
** Returns 0 if every wait() succeeded, or 1 if any wait() call failed.
*/
static int	wait_children(int count)
{
	int	status;
	int	has_error;

	has_error = 0;
	while (count > 0)
	{
		if (wait(&status) < 0)
			has_error = 1;
		count--;
	}
	return (has_error);
}

/*
** Child setup for command `cmd`: attaches `prev_fd` to stdin and `pipefd[1]`
** (when `has_next` is true) to stdout, closes all extra fds, and execs.
**
** Ordering matters if stdin/stdout were closed before calling picoshell():
**   1. Handle `prev_fd -> STDIN_FILENO` first, closing `prev_fd` only if it
**      is not already STDIN_FILENO.
**   2. If `has_next`, close `pipefd[0]` (unless it somehow equals 0, which
**      cannot happen if step 1 just occupied fd 0), then dup2 `pipefd[1]` to
**      STDOUT_FILENO and close `pipefd[1]` if it differs from STDOUT_FILENO.
*/
static void	run_child(char **cmd, int prev_fd, int pipefd[2], int has_next)
{
	if (prev_fd >= 0 && prev_fd != STDIN_FILENO)
	{
		if (dup2(prev_fd, STDIN_FILENO) < 0)
		{
			close(prev_fd);
			if (has_next)
			{
				close(pipefd[0]);
				close(pipefd[1]);
			}
			exit(1);
		}
		close(prev_fd);
	}
	if (has_next)
	{
		if (pipefd[0] != STDIN_FILENO || prev_fd < 0)
			close(pipefd[0]);
		if (pipefd[1] != STDOUT_FILENO)
		{
			if (dup2(pipefd[1], STDOUT_FILENO) < 0)
			{
				close(pipefd[1]);
				exit(1);
			}
			close(pipefd[1]);
		}
	}
	execvp(cmd[0], cmd);
	exit(1);
}

/*
** Executes the NULL-terminated pipeline `cmds`.
** Returns 0 on success, 1 on internal syscall/argument error.
*/
int	picoshell(char **cmds[])
{
	int		i;
	int		has_next;
	int		prev_fd;
	int		pipefd[2];
	int		spawned;
	pid_t	pid;

	if (!cmds)
		return (1);
	if (!cmds[0])
		return (0);
	/* Use -1 (not 0) as sentinel so a closed stdin (fd 0) still works */
	prev_fd = -1;
	spawned = 0;
	i = 0;
	while (cmds[i])
	{
		has_next = (cmds[i + 1] != NULL);
		pipefd[0] = -1;
		pipefd[1] = -1;
		if (has_next && pipe(pipefd) < 0)
		{
			close_if_open(prev_fd);
			wait_children(spawned);
			return (1);
		}
		pid = fork();
		if (pid < 0)
		{
			close_if_open(pipefd[0]);
			close_if_open(pipefd[1]);
			close_if_open(prev_fd);
			wait_children(spawned);
			return (1);
		}
		if (pid == 0)
			run_child(cmds[i], prev_fd, pipefd, has_next);
		/* Parent: close previous read end and current write end */
		close_if_open(prev_fd);
		if (has_next)
		{
			close(pipefd[1]);
			prev_fd = pipefd[0];
		}
		else
			prev_fd = -1;
		spawned++;
		i++;
	}
	return (wait_children(spawned));
}

#ifdef TEST_MAIN
#include <stdio.h>

int	main(void)
{
	char	*c1[] = {"echo", "squalala", NULL};
	char	*c2[] = {"cat", NULL};
	char	*c3[] = {"sed", "s/a/b/g", NULL};
	char	**cmds1[] = {c1, c2, c3, NULL};
	char	*g1[] = {"echo", "hello", NULL};
	char	*g2[] = {"grep", "xyz", NULL};
	char	**cmds2[] = {g1, g2, NULL};

	printf("pipeline 1 returned: %d\n", picoshell(cmds1));
	printf("grep no-match returned: %d\n", picoshell(cmds2));
	return (0);
}
#endif
