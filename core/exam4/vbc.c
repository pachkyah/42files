/* ************************************************************************** */
/*                                                                            */
/*   vbc.c - Evaluate single-digit arithmetic expressions (+, *, parentheses) */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     malloc, calloc, realloc, free, printf, isdigit, write                  */
/*     (Note: exit() is NOT allowed -- errors unwind back to main() via       */
/*      p->err and return 1.)                                                 */
/*                                                                            */
/* ************************************************************************** */

#include "vbc.h"
#include <unistd.h>

/*
** Writes all `len` bytes from `buf` to stdout using write().
** Using write() directly (instead of buffered printf()) detects syscall
** failures such as a closed stdout (EBADF) or broken pipe (EPIPE) right away
** so main() can return 1 without relying on fflush() (not allowed here).
*/
static int	write_all(const char *buf, size_t len)
{
	ssize_t	written;

	while (len > 0)
	{
		written = write(STDOUT_FILENO, buf, len);
		if (written <= 0)
			return (-1);
		buf += written;
		len -= (size_t)written;
	}
	return (0);
}

/*
** Formats signed integer `n` in base 10 followed by '\n' into a stack buffer
** and writes it to stdout. Converts via `long` so INT_MIN cannot overflow.
*/
static int	print_result(int n)
{
	char	buf[32];
	size_t	i;
	long	val;
	long	div;

	val = n;
	i = 0;
	if (val < 0)
	{
		buf[i++] = '-';
		val = -val;
	}
	div = 1;
	while (val / div >= 10)
		div *= 10;
	while (div > 0)
	{
		buf[i++] = (char)('0' + (val / div));
		val %= div;
		div /= 10;
	}
	buf[i++] = '\n';
	return (write_all(buf, i));
}

/*
** Reports the first unexpected token encountered and marks `p->err = 1` so
** all active recursive calls stop immediately and unwind to main().
** Checking `!p->err` prevents printing a second error message while unwinding.
*/
static int	unexpected_token(t_parser *p, char c)
{
	if (!p->err)
	{
		p->err = 1;
		if (c == '\0')
			printf("Unexpected end of input\n");
		else
			printf("Unexpected token '%c'\n", c);
	}
	return (0);
}

/*
** factor -> DIGIT | '(' expr ')'
**
** Note: isdigit() expects an EOF value or an `unsigned char` value. Casting
** plain `char` to `(unsigned char)` avoids undefined behavior if the input
** contains non-ASCII bytes (>= 128) on platforms where `char` is signed.
*/
int	parse_factor(t_parser *p)
{
	char	c;
	int		val;

	if (p->err)
		return (0);
	c = p->str[p->pos];
	if (c == '\0')
		return (unexpected_token(p, '\0'));
	if (isdigit((unsigned char)c))
	{
		p->pos++;
		return (c - '0');
	}
	if (c == '(')
	{
		p->pos++;
		val = parse_expr(p);
		if (p->err)
			return (0);
		if (p->str[p->pos] != ')')
			return (unexpected_token(p, p->str[p->pos]));
		p->pos++;
		return (val);
	}
	return (unexpected_token(p, c));
}

/*
** term -> factor { '*' factor }
** Evaluates one or more factors left-to-right under multiplication.
*/
int	parse_term(t_parser *p)
{
	int	val;
	int	rhs;

	val = parse_factor(p);
	while (!p->err && p->str[p->pos] == '*')
	{
		p->pos++;
		rhs = parse_factor(p);
		if (p->err)
			return (0);
		val *= rhs;
	}
	return (val);
}

/*
** expr -> term { '+' term }
** Evaluates one or more terms left-to-right under addition.
*/
int	parse_expr(t_parser *p)
{
	int	val;
	int	rhs;

	val = parse_term(p);
	while (!p->err && p->str[p->pos] == '+')
	{
		p->pos++;
		rhs = parse_term(p);
		if (p->err)
			return (0);
		val += rhs;
	}
	return (val);
}

int	main(int argc, char **argv)
{
	t_parser	p;
	int			result;

	if (argc != 2)
		return (1);
	p.str = argv[1];
	p.pos = 0;
	p.err = 0;
	result = parse_expr(&p);
	if (p.err)
		return (1);
	/* Reject leftover characters such as extra ')' or a second digit ('12'). */
	if (p.str[p.pos] != '\0')
	{
		unexpected_token(&p, p.str[p.pos]);
		return (1);
	}
	/* Write result unbuffered so closed stdout / EPIPE reliably returns 1. */
	if (print_result(result) < 0)
		return (1);
	return (0);
}
