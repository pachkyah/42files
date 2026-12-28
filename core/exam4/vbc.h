/* ************************************************************************** */
/*                                                                            */
/*   vbc.h - Header for the vbc arithmetic expression evaluator               */
/*                                                                            */
/*   Grammar (encodes operator precedence without needing a separate AST):    */
/*     expr   -> term   { '+' term   }     (lowest precedence: addition)      */
/*     term   -> factor { '*' factor }     (higher precedence: multiplication)*/
/*     factor -> DIGIT | '(' expr ')'      (highest: single digit or parens)  */
/*                                                                            */
/*   Why this grammar evaluates `3+4*5` as 23 instead of 35:                  */
/*     parse_expr() reads a `term` (`3`), sees '+', and reads another `term`. */
/*     That second `term` consumes `4*5` completely (`20`) before returning   */
/*     to parse_expr(), which then computes `3 + 20 = 23`.                    */
/*     Parentheses override precedence because parse_factor() calls back into */
/*     parse_expr() when it encounters '('.                                   */
/*                                                                            */
/* ************************************************************************** */

#ifndef VBC_H
#define VBC_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

/*
** Parser state passed down through every recursive call:
**   - str: input expression string
**   - pos: current index inside `str` (size_t avoids int overflow)
**   - err: set to 1 on the first syntax or output error so recursion unwinds
**          cleanly to main() without calling the forbidden exit() function
*/
typedef struct s_parser
{
	const char	*str;
	size_t		pos;
	int			err;
}				t_parser;

int	parse_expr(t_parser *p);
int	parse_term(t_parser *p);
int	parse_factor(t_parser *p);

#endif
