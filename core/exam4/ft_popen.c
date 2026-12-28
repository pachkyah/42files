/* ************************************************************************** */
/*                                                                            */
/*   ft_popen.c - Minimal popen() returning a raw file descriptor             */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     pipe, fork, dup2, execvp, close, exit                                  */
/*                                                                            */
/*   How a pipe connects parent and child:                                    */
/*     pipe(fd) creates a one-way kernel buffer:                              */
/*       - fd[0] is the read end                                              */
/*       - fd[1] is the write end                                             */
/*     After fork(), BOTH processes own copies of fd[0] and fd[1].            */
/*       - type == 'r': parent reads from fd[0], child writes stdout -> fd[1] */
/*       - type == 'w': parent writes to fd[1], child reads stdin <- fd[0]    */
/*     Every unused pipe end MUST be closed in both processes so readers see  */
/*     EOF when the writer exits and writers receive SIGPIPE/EPIPE when the   */
/*     reader exits, and to avoid leaking file descriptors.                   */
/*                                                                            */
/* ************************************************************************** */

#include <unistd.h>
#include <sys/types.h>
#include <stdlib.h>

/*
** Runs the child side of ft_popen: wires the pipe to stdin or stdout, closes
** all temporary pipe descriptors, and replaces the process image with execvp.
**
** Subtle edge case handled here (closed stdin/stdout):
**   If the caller closed fd 0 or fd 1 before calling ft_popen(), pipe() may
**   reuse fd 0 or fd 1 for one of the pipe ends! Closing the *unused* end
**   BEFORE calling dup2(), and only closing `use_fd` when `use_fd != target`,
**   guarantees we never accidentally close our freshly redirected fd.
*/
static void	run_child(const char *file, char *const argv[], int pipefd[2],
				char type)
{
	int	use_fd;
	int	unused_fd;
	int	target_fd;

	if (type == 'r')
	{
		/* Child writes its stdout into the pipe's write end */
		use_fd = pipefd[1];
		unused_fd = pipefd[0];
		target_fd = STDOUT_FILENO;
	}
	else
	{
		/* Child reads its stdin from the pipe's read end */
		use_fd = pipefd[0];
		unused_fd = pipefd[1];
		target_fd = STDIN_FILENO;
	}
	/* Close the end this child does not need BEFORE dup2() */
	if (unused_fd != target_fd)
		close(unused_fd);
	/* Duplicate only if the pipe end is not already at target_fd */
	if (use_fd != target_fd)
	{
		if (dup2(use_fd, target_fd) < 0)
		{
			close(use_fd);
			exit(1);
		}
		close(use_fd);
	}
	execvp(file, argv);
	/* execvp only returns if launching the program failed */
	exit(1);
}

/*
** Spawns `file` with arguments `argv` using execvp().
**   - type == 'r': returns an fd connected to the child's stdout (for reading)
**   - type == 'w': returns an fd connected to the child's stdin (for writing)
** Returns -1 on invalid arguments or syscall failure without leaking fds.
*/
int	ft_popen(const char *file, char *const argv[], char type)
{
	int		pipefd[2];
	pid_t	pid;

	if (!file || !argv || (type != 'r' && type != 'w'))
		return (-1);
	if (pipe(pipefd) < 0)
		return (-1);
	pid = fork();
	if (pid < 0)
	{
		/* fork failed: close both ends so nothing leaks */
		close(pipefd[0]);
		close(pipefd[1]);
		return (-1);
	}
	if (pid == 0)
		run_child(file, argv, pipefd, type);
	/* Parent: close the end only the child uses, return the other end */
	if (type == 'r')
	{
		close(pipefd[1]);
		return (pipefd[0]);
	}
	close(pipefd[0]);
	return (pipefd[1]);
}

#ifdef TEST_MAIN
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

int	main(void)
{
	char	buf[1024];
	int		fd;
	ssize_t	n;

	/* Test 'r' mode: read stdout of `echo hello from ft_popen` */
	fd = ft_popen("echo", (char *const []){"echo", "hello from ft_popen", NULL}, 'r');
	if (fd < 0)
		return (1);
	while ((n = read(fd, buf, sizeof(buf) - 1)) > 0)
		write(STDOUT_FILENO, buf, (size_t)n);
	close(fd);
	wait(NULL);

	/* Test 'w' mode: write to stdin of `cat` */
	fd = ft_popen("cat", (char *const []){"cat", NULL}, 'w');
	if (fd < 0)
		return (1);
	write(fd, "written via mode w\n", 19);
	close(fd);
	wait(NULL);

	/* Test invalid type */
	if (ft_popen("ls", (char *const []){"ls", NULL}, 'x') != -1)
		return (1);
	printf("ft_popen tests passed!\n");
	return (0);
}
#endif
