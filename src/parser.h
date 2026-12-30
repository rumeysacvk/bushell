#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

/*
 * Tokenizer: splits a command line into words, handling double quotes,
 * the escape character (\) and the redirection operators > and >>.
 */

typedef struct {
	char **argv;       /* token strings */
	int *is_operator;  /* 1 if the token is an unquoted > or >> */
	size_t argc;       /* number of tokens */
} TokenList;

/* Returns 0 on success, -1 on a syntax error (unclosed quote or a
 * trailing backslash). On success the caller must call free_tokens(). */
int tokenize(const char *line, TokenList *tl);
void free_tokens(TokenList *tl);

#endif
