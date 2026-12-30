#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "output.h"
#include "util.h"

static int capturing = 0;
static char *capture_buf = NULL;
static size_t capture_len = 0;

void print_error(void)
{
	printf("bushell: error\n");
}

void out_str(const char *s)
{
	size_t len;

	if (!capturing) {
		printf("%s", s);
		return;
	}
	len = strlen(s);
	capture_buf = realloc(capture_buf, capture_len + len + 1);
	memcpy(capture_buf + capture_len, s, len + 1);
	capture_len += len;
}

void print_dir_path(Directory *dir)
{
	if (dir == root) {
		out_str("/");
		return;
	}
	if (dir->parent != root)
		print_dir_path(dir->parent);
	out_str("/");
	out_str(dir->name);
}

void capture_begin(void)
{
	capturing = 1;
	capture_buf = NULL;
	capture_len = 0;
}

char *capture_end(size_t *len)
{
	char *buf = capture_buf ? capture_buf : copy_string("");

	*len = capture_len;
	capturing = 0;
	capture_buf = NULL;
	capture_len = 0;
	return buf;
}
