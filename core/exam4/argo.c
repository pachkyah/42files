/* ************************************************************************** */
/*                                                                            */
/*   argo.c - Recursive-descent JSON parser                                   */
/*                                                                            */
/*   Allowed functions:                                                       */
/*     getc, ungetc, printf, malloc, calloc, realloc, free, isdigit,          */
/*     fscanf, write                                                          */
/*                                                                            */
/*   How it works (LL(1) recursive descent):                                  */
/*     A single character of lookahead (`getc` followed by `ungetc`) is       */
/*     enough to decide which JSON construct comes next:                      */
/*       - '{'            -> map    (parse_map)                               */
/*       - '"'            -> string (parse_string)                            */
/*       - '-' or '0'..'9'-> int    (parse_int)                               */
/*       - EOF            -> "Unexpected end of input\n"                      */
/*       - anything else  -> "Unexpected token '<c>'\n"                       */
/*                                                                            */
/*     Maps recursively call parse_value() for each entry's value, so nested  */
/*     objects like {"a":{"b":1}} work naturally. Whitespace is rejected as   */
/*     an unexpected token per the subject.                                   */
/*                                                                            */
/* ************************************************************************** */

#include "argo.h"
#include <stdlib.h>
#include <ctype.h>

static int	parse_value(json *dst, FILE *stream);
static int	parse_string(char **str_dst, FILE *stream);
static int	parse_int(int *int_dst, FILE *stream);
static int	parse_map(json *dst, FILE *stream);

/*
** Prints the exact error format required by the subject to stdout and
** returns -1 so callers can write `return (unexpected_token(c));`.
*/
static int	unexpected_token(int c)
{
	if (c == EOF)
		printf("Unexpected end of input\n");
	else
		printf("Unexpected token '%c'\n", c);
	return (-1);
}

/*
** Resets `*dst` to a safe, heap-free empty node.
** Calling this before returning -1 ensures a caller that unconditionally
** invokes free_json(dst) after a failed argo() call will not read
** uninitialized pointers.
*/
static void	reset_json_node(json *dst)
{
	dst->type = JSON_INT;
	dst->u.integer = 0;
}

/*
** Recursively releases all heap memory owned by a json AST node.
** Note: it frees the *contents* of `j`, not `j` itself (so callers can pass
** a stack-allocated root node like `json root; free_json(&root);`).
*/
static void	free_json(json *j)
{
	int	i;

	if (!j)
		return ;
	if (j->type == JSON_STRING)
	{
		free(j->u.string);
		j->u.string = NULL;
	}
	else if (j->type == JSON_MAP)
	{
		i = 0;
		while (i < j->u.map.size)
		{
			free(j->u.map.pairs[i].key);
			free_json(j->u.map.pairs[i].value);
			free(j->u.map.pairs[i].value);
			i++;
		}
		free(j->u.map.pairs);
		j->u.map.pairs = NULL;
		j->u.map.size = 0;
	}
}

/*
** Releases a partially built array of `size` map pairs on parse failure.
*/
static void	free_pairs(t_pair *pairs, int size)
{
	int	i;

	i = 0;
	while (i < size)
	{
		free(pairs[i].key);
		free_json(pairs[i].value);
		free(pairs[i].value);
		i++;
	}
	free(pairs);
}

/*
** Parses a JSON string literal: "..."
** Escaping is supported only for `\\` and `\"` per the subject.
**
** The buffer starts at 16 bytes and doubles whenever it runs out of room
** (amortized O(1) per character). On any error, the buffer is freed so
** nothing leaks.
*/
static int	parse_string(char **str_dst, FILE *stream)
{
	int		c;
	int		len;
	int		cap;
	char	*buf;
	char	*new_buf;

	c = getc(stream);
	if (c != '"')
		return (unexpected_token(c));
	cap = 16;
	len = 0;
	buf = malloc((size_t)cap);
	if (!buf)
		return (-1);
	while ((c = getc(stream)) != EOF)
	{
		if (c == '"')
		{
			buf[len] = '\0';
			*str_dst = buf;
			return (1);
		}
		if (c == '\\')
		{
			/* Escape sequence: read the escaped character */
			c = getc(stream);
			if (c == EOF)
			{
				free(buf);
				return (unexpected_token(EOF));
			}
			if (c != '\\' && c != '"')
			{
				/* Only \\ and \" are allowed by the subject */
				free(buf);
				return (unexpected_token(c));
			}
		}
		/* Keep space for the new character plus the trailing '\0' */
		if (len + 1 >= cap)
		{
			cap *= 2;
			new_buf = realloc(buf, (size_t)cap);
			if (!new_buf)
			{
				free(buf);
				return (-1);
			}
			buf = new_buf;
		}
		buf[len++] = (char)c;
	}
	/* Hit EOF before the closing '"' */
	free(buf);
	return (unexpected_token(EOF));
}

/*
** Parses a signed base-10 integer using fscanf("%d"), matching the subject's
** instruction ("basic ints like scanf(\"%d\")").
**
** Why we check the first character first:
**   fscanf("%d") silently skips leading whitespace and accepts a leading '+',
**   both of which are invalid JSON tokens here. Checking that the first byte
**   is strictly '-' or a digit prevents that before pushing it back with
**   ungetc() for fscanf() to parse.
**
** Note on edge cases:
**   - On "-" followed by non-digit (e.g. "-a", "- 5", "--5"), fscanf consumes
**     '-' and fails to match a digit, leaving the offending char in `stream`
**     so the follow-up getc() reports it accurately.
**   - On "-" at EOF, getc() returns EOF and prints "Unexpected end of input".
**   - Very large integers outside `int` range follow fscanf("%d") behavior.
*/
static int	parse_int(int *int_dst, FILE *stream)
{
	int	c;
	int	val;

	c = getc(stream);
	if (c == EOF)
		return (unexpected_token(EOF));
	if (c != '-' && !isdigit(c))
		return (unexpected_token(c));
	ungetc(c, stream);
	if (fscanf(stream, "%d", &val) != 1)
	{
		c = getc(stream);
		return (unexpected_token(c));
	}
	*int_dst = val;
	return (1);
}

/*
** Parses a JSON object/map: { "key":value, "key":value, ... } or {}.
**
** Notice we keep `pairs` and `size` in local variables while parsing and only
** assign them to `dst` once the closing '}' is matched. That way, any failure
** cleans up cleanly via free_pairs() and resets `dst`.
*/
static int	parse_map(json *dst, FILE *stream)
{
	int		c;
	t_pair	*pairs;
	t_pair	*new_pairs;
	int		size;
	int		cap;
	char	*key;
	json	*val_node;

	c = getc(stream);
	if (c != '{')
		return (unexpected_token(c));
	/* Fast path for empty map "{}" */
	c = getc(stream);
	if (c == '}')
	{
		dst->type = JSON_MAP;
		dst->u.map.pairs = NULL;
		dst->u.map.size = 0;
		return (1);
	}
	if (c == EOF)
		return (unexpected_token(EOF));
	ungetc(c, stream);
	size = 0;
	cap = 4;
	pairs = malloc((size_t)cap * sizeof(t_pair));
	if (!pairs)
		return (-1);
	while (1)
	{
		/* 1. Key must be a quoted string */
		if (parse_string(&key, stream) != 1)
		{
			free_pairs(pairs, size);
			return (-1);
		}
		/* 2. Colon separator ':' */
		c = getc(stream);
		if (c != ':')
		{
			free(key);
			free_pairs(pairs, size);
			return (unexpected_token(c));
		}
		/* 3. Value (any JSON value, recursively) */
		val_node = malloc(sizeof(json));
		if (!val_node)
		{
			free(key);
			free_pairs(pairs, size);
			return (-1);
		}
		reset_json_node(val_node);
		if (parse_value(val_node, stream) != 1)
		{
			free(key);
			free(val_node);
			free_pairs(pairs, size);
			return (-1);
		}
		/* 4. Grow the pair array if needed */
		if (size >= cap)
		{
			cap *= 2;
			new_pairs = realloc(pairs, (size_t)cap * sizeof(t_pair));
			if (!new_pairs)
			{
				free(key);
				free_json(val_node);
				free(val_node);
				free_pairs(pairs, size);
				return (-1);
			}
			pairs = new_pairs;
		}
		pairs[size].key = key;
		pairs[size].value = val_node;
		size++;
		/* 5. After a pair, only ',' (another pair) or '}' (end) is valid */
		c = getc(stream);
		if (c == '}')
			break ;
		if (c != ',')
		{
			free_pairs(pairs, size);
			return (unexpected_token(c));
		}
	}
	dst->type = JSON_MAP;
	dst->u.map.pairs = pairs;
	dst->u.map.size = size;
	return (1);
}

/*
** Dispatches parsing of any JSON value based on a 1-character lookahead.
** On failure, `dst` is left in a safe empty state.
*/
static int	parse_value(json *dst, FILE *stream)
{
	int	c;
	int	ok;

	reset_json_node(dst);
	c = getc(stream);
	if (c == EOF)
		return (unexpected_token(EOF));
	ungetc(c, stream);
	if (c == '{')
		ok = parse_map(dst, stream);
	else if (c == '"')
	{
		dst->type = JSON_STRING;
		ok = parse_string(&(dst->u.string), stream);
	}
	else if (c == '-' || isdigit(c))
	{
		dst->type = JSON_INT;
		ok = parse_int(&(dst->u.integer), stream);
	}
	else
	{
		c = getc(stream);
		return (unexpected_token(c));
	}
	if (ok != 1)
		reset_json_node(dst);
	return (ok);
}

/*
** Entry point required by the subject.
** Parses a single JSON value from `stream` into `*dst`, then verifies that
** no unexpected trailing characters remain before EOF.
**
** Note: The subject states spaces are invalid tokens and its examples use
** `echo -n`. Checking for EOF here rejects inputs like `123abc` or `{} `.
*/
int	argo(json *dst, FILE *stream)
{
	int	trailing;

	if (!dst || !stream)
		return (-1);
	if (parse_value(dst, stream) != 1)
		return (-1);
	trailing = getc(stream);
	if (trailing != EOF)
	{
		free_json(dst);
		reset_json_node(dst);
		return (unexpected_token(trailing));
	}
	return (1);
}

#ifdef TEST_MAIN

/*
** Prints a string with `\` and `"` re-escaped so round-tripped JSON output
** matches the input format.
*/
static void	print_escaped_string(const char *s)
{
	printf("\"");
	while (*s)
	{
		if (*s == '\\' || *s == '"')
			printf("\\%c", *s);
		else
			printf("%c", *s);
		s++;
	}
	printf("\"");
}

/*
** Serializes a parsed json AST back to stdout for manual testing.
*/
static void	print_json(const json *j)
{
	int	i;

	if (!j)
		return ;
	if (j->type == JSON_INT)
		printf("%d", j->u.integer);
	else if (j->type == JSON_STRING)
		print_escaped_string(j->u.string);
	else if (j->type == JSON_MAP)
	{
		printf("{");
		i = 0;
		while (i < j->u.map.size)
		{
			print_escaped_string(j->u.map.pairs[i].key);
			printf(":");
			print_json(j->u.map.pairs[i].value);
			if (i + 1 < j->u.map.size)
				printf(",");
			i++;
		}
		printf("}");
	}
}

int	main(int argc, char **argv)
{
	FILE	*stream;
	json	root;

	if (argc > 1)
	{
		stream = fopen(argv[1], "r");
		if (!stream)
		{
			perror("fopen");
			return (1);
		}
	}
	else
		stream = stdin;
	if (argo(&root, stream) == 1)
	{
		print_json(&root);
		printf("\n");
		free_json(&root);
	}
	else
	{
		if (stream != stdin)
			fclose(stream);
		return (1);
	}
	if (stream != stdin)
		fclose(stream);
	return (0);
}
#endif
