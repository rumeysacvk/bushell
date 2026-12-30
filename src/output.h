#ifndef OUTPUT_H
#define OUTPUT_H

#include <stddef.h>

#include "fs.h"

/*
 * Output layer. Commands print through out_str() so that their output can
 * be captured for redirection (> and >>). Errors always go to stdout.
 */

void print_error(void);
void out_str(const char *s);

/* Prints the absolute path of dir, e.g. "/home/user". */
void print_dir_path(Directory *dir);

/* Between capture_begin() and capture_end(), out_str() writes into a
 * buffer. capture_end() returns that buffer (malloc'ed, never NULL; the
 * caller frees it) and stores its length in *len. */
void capture_begin(void);
char *capture_end(size_t *len);

#endif
