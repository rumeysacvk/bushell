#include <stdlib.h>
#include <string.h>

#include "util.h"

char *copy_string(const char *s)
{
	size_t len = strlen(s);
	char *copy = malloc(len + 1);

	memcpy(copy, s, len + 1);
	return copy;
}
