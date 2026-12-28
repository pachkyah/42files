/* ************************************************************************** */
/*                                                                            */
/*   argo.h - Header for the argo JSON parser                                 */
/*                                                                            */
/*   NOTE FOR EXAM:                                                           */
/*   The subject says "Expected files: argo.c" and refers to the AST types    */
/*   declared in the evaluator-provided argo.h. This local header lets argo.c */
/*   compile and be tested standalone. If the evaluator supplies a different  */
/*   argo.h (different enum names, field names, or `size_t size` instead of   */
/*   `int size`), adapt the struct/enum references in argo.c to match it.     */
/*                                                                            */
/* ************************************************************************** */

#ifndef ARGO_H
#define ARGO_H

#include <stdio.h>

/*
** Supported JSON AST node types.
** Per the subject, only maps (objects), strings, and integers are supported.
*/
typedef enum e_json_type
{
	JSON_MAP,
	JSON_STRING,
	JSON_INT
}				t_json_type;

struct s_json;

/*
** A single key-value entry inside a JSON map (`{"key": value}`).
** `key` is a heap-allocated C string; `value` is a heap-allocated AST node.
*/
typedef struct s_pair
{
	char			*key;
	struct s_json	*value;
}				t_pair;

/*
** A JSON AST node (typed `json` as required by the subject signature).
** A tagged union stores the active type in `type` and its payload in `u`:
**   - JSON_INT    -> u.integer
**   - JSON_STRING -> u.string (heap-allocated)
**   - JSON_MAP    -> u.map.pairs (heap-allocated array) and u.map.size
*/
typedef struct s_json
{
	t_json_type		type;
	union
	{
		int			integer;
		char		*string;
		struct
		{
			t_pair	*pairs;
			int		size;
		}			map;
	}				u;
}				json;

/*
** Parses JSON from `stream` into `*dst`.
** Returns 1 on success, -1 on failure (printing the required error message
** to stdout on syntax errors).
*/
int	argo(json *dst, FILE *stream);

#endif
