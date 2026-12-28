/* ************************************************************************** */
/*                                                                            */
/*   microshell.c - Minimal shell supporting '|', ';', and built-in `cd`      */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     malloc, free, write, close, fork, waitpid, signal, kill, exit, chdir,  */
/*     execve, dup, dup2, pipe, strcmp, strncmp                               */
/*     (Note: wait() is NOT allowed -- we must use waitpid().)                */
/*                                                                            */
/*   Architecture:                                                            */
/*     argv is split on the fly at ";" and "|" delimiters (no heap needed).   */
/*     - `execve` is used directly without PATH lookup (subject requirement). */
/*     - `cd` runs in the parent process because changing directory in a      */
/*       forked child would not affect the shell itself.                      */
/*     - Pipelines keep at most ONE carry-over read fd (`fd_in`, or -1 when   */
/*       none exists) open in the parent between commands, plus the current   */
/*       pipe pair during fork. So even hundreds of "|" use only ~3 extra fds */
/*       (well under the < 30 open-file limit).                               */
/*     - We track `children` (the count of unwaited forked processes) and     */
/*       reap them with waitpid(-1, &status, 0). Tracking the count lets us   */
/*       treat ANY negative return from waitpid() as a fatal syscall error    */
/*       without needing `errno` (which is not in the allowed list).          */
/*                                                                            */
/* ************************************************************************** */

#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>

/*
** Writes a NUL-terminated string to `fd` using write().
** Returns 0 on success (writes the full string), -1 on write error.
*/
static int	ft_putstr_fd(const char *s, int fd)
{
	int		len;
	ssize_t	written;

	len = 0;
	while (s && s[len])
		len++;
	while (len > 0)
	{
		written = write(fd, s, (size_t)len);
		if (written < 0)
			return (-1);
		s += written;
		len -= (int)written;
	}
	return (0);
}

/*
** Fatal error helper required by the subject:
** prints "error: fatal\n" to stderr and exits immediately.
*/
static void	fatal(void)
{
	ft_putstr_fd("error: fatal\n", STDERR_FILENO);
	exit(1);
}

/*
** Safe close wrapper that triggers fatal() if close() fails.
*/
static void	close_fd(int fd)
{
	if (fd >= 0 && close(fd) < 0)
		fatal();
}

/*
** Reaps `*children` forked child processes using waitpid() (not wait()).
** Resets `*children` to 0 when done.
*/
static void	wait_all(int *children)
{
	int	status;

	while (*children > 0)
	{
		if (waitpid(-1, &status, 0) < 0)
			fatal();
		(*children)--;
	}
}

/*
** Discards any active pipeline carry-over fd and waits for pending children.
** Called at pipeline boundaries (";", before `cd`, on empty segments, and
** before main() returns) so a pipe fd never leaks into an unrelated command.
*/
static void	flush_pipeline(int *fd_in, int *children)
{
	if (*fd_in >= 0)
	{
		close_fd(*fd_in);
		*fd_in = -1;
	}
	wait_all(children);
}

/*
** Built-in `cd` command. Must take exactly one path argument (i == 2).
** Errors are printed to stderr and do NOT exit the shell.
*/
static void	run_cd(char **cmd, int i)
{
	if (i != 2)
		ft_putstr_fd("error: cd: bad arguments\n", STDERR_FILENO);
	else if (chdir(cmd[1]) < 0)
	{
		ft_putstr_fd("error: cd: cannot change directory to ", STDERR_FILENO);
		ft_putstr_fd(cmd[1], STDERR_FILENO);
		ft_putstr_fd("\n", STDERR_FILENO);
	}
}

/*
** Executes a single command `argv[0 .. i-1]` in a child process.
** `has_pipe` is 1 when `argv[i]` is "|", 0 otherwise.
** Updates `*fd_in` and `*children` in the parent.
**
** Why we wait only when !has_pipe:
**   Forking every stage of a pipeline before calling waitpid() allows all
**   stages to run concurrently, avoiding deadlocks when output exceeds the
**   pipe buffer size (~64 KiB).
*/
static int	execute(char **argv, char **envp, int i, int *fd_in, int *children)
{
	int		has_pipe;
	int		fd[2];
	pid_t	pid;

	has_pipe = (argv[i] && strcmp(argv[i], "|") == 0);
	fd[0] = -1;
	fd[1] = -1;
	if (has_pipe && pipe(fd) < 0)
	{
		close_fd(*fd_in);
		fatal();
	}
	pid = fork();
	if (pid < 0)
	{
		close_fd(fd[0]);
		close_fd(fd[1]);
		close_fd(*fd_in);
		fatal();
	}
	if (pid == 0)
	{
		/* --- CHILD PROCESS --- */
		/* Terminate argv slice for execve (safe: child has its own copy). */
		argv[i] = NULL;
		/* Wire previous pipe read end to stdin (if any). */
		if (*fd_in >= 0 && *fd_in != STDIN_FILENO)
		{
			if (dup2(*fd_in, STDIN_FILENO) < 0)
				fatal();
			close_fd(*fd_in);
		}
		/* Wire current pipe write end to stdout (if followed by "|"). */
		if (has_pipe)
		{
			if (fd[0] != STDIN_FILENO || *fd_in < 0)
				close_fd(fd[0]);
			if (fd[1] != STDOUT_FILENO)
			{
				if (dup2(fd[1], STDOUT_FILENO) < 0)
					fatal();
				close_fd(fd[1]);
			}
		}
		execve(argv[0], argv, envp);
		ft_putstr_fd("error: cannot execute ", STDERR_FILENO);
		ft_putstr_fd(argv[0], STDERR_FILENO);
		ft_putstr_fd("\n", STDERR_FILENO);
		exit(1);
	}
	/* --- PARENT PROCESS --- */
	(*children)++;
	close_fd(*fd_in);
	if (has_pipe)
	{
		close_fd(fd[1]);
		*fd_in = fd[0];
	}
	else
		*fd_in = -1;
	return (has_pipe);
}

int	main(int argc, char **argv, char **envp)
{
	int	i;
	int	fd_in;
	int	children;
	int	has_pipe;

	(void)argc;
	/* -1 means no carry-over pipe fd (safer than 0 if stdin was closed). */
	fd_in = -1;
	children = 0;
	/* Skip program name argv[0]. */
	argv++;
	while (*argv)
	{
		/* Advance `i` to the next delimiter (";" or "|") or end of argv. */
		i = 0;
		while (argv[i] && strcmp(argv[i], ";") && strcmp(argv[i], "|"))
			i++;
		if (i == 0)
		{
			/* Empty segment (e.g. leading ";" or "| ;"): end any open pipe. */
			flush_pipeline(&fd_in, &children);
		}
		else if (strcmp(argv[0], "cd") == 0)
		{
			/* Do not leak an open pipe fd from a preceding "|" into/past cd. */
			flush_pipeline(&fd_in, &children);
			run_cd(argv, i);
		}
		else
		{
			has_pipe = execute(argv, envp, i, &fd_in, &children);
			if (!has_pipe)
				wait_all(&children);
		}
		/* Move past the delimiter, or stop if we reached the NULL sentinel. */
		if (!argv[i])
			break ;
		argv += i + 1;
	}
	/* Handles trailing "|" with no following command (e.g. `/bin/ls "|"`). */
	flush_pipeline(&fd_in, &children);
	return (0);
}
