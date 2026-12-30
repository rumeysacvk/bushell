#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "util.h"

static void add_token(TokenList *tl, const char *text, int was_quoted)
{
	tl->argv = realloc(tl->argv, (tl->argc + 1) * sizeof(char *));
	tl->is_operator = realloc(tl->is_operator, (tl->argc + 1) * sizeof(int));

	tl->argv[tl->argc] = copy_string(text);
	tl->is_operator[tl->argc] = !was_quoted &&
		(strcmp(text, ">") == 0 || strcmp(text, ">>") == 0);
	tl->argc++;
}

void free_tokens(TokenList *tl)
{
	size_t i;

	for (i = 0; i < tl->argc; i++)
		free(tl->argv[i]);
	free(tl->argv);
	free(tl->is_operator);
	tl->argv = NULL;
	tl->is_operator = NULL;
	tl->argc = 0;
}

int tokenize(const char *line, TokenList *tl)
{
	size_t len = strlen(line);
	char *buf = malloc(len + 1);  /* a token can never be longer than the line */
	size_t blen = 0;
	int in_token = 0;    /* inside a word? */
	int in_quotes = 0;   /* inside "..."? */
	int was_quoted = 0;  /* did this word use quotes or \ ? */
	size_t i;

	tl->argv = NULL;
	tl->is_operator = NULL;
	tl->argc = 0;

	for (i = 0; i < len; i++) {
		char c = line[i];

		if (c == '\\') {
			if (i + 1 >= len)
				goto fail;
			buf[blen++] = line[++i];
			in_token = 1;
			was_quoted = 1;
		} else if (c == '"') {
			in_quotes = !in_quotes;
			in_token = 1;
			was_quoted = 1;
		} else if (!in_quotes && (c == ' ' || c == '\t')) {
			if (in_token) {
				buf[blen] = '\0';
				add_token(tl, buf, was_quoted);
				blen = 0;
				in_token = 0;
				was_quoted = 0;
			}
		} else {
			buf[blen++] = c;
			in_token = 1;
		}
	}

	if (in_quotes)
		goto fail;

	if (in_token) {
		buf[blen] = '\0';
		add_token(tl, buf, was_quoted);
	}
	free(buf);
	return 0;

fail:
	free(buf);
	free_tokens(tl);
	return -1;
}
