#ifndef COMMANDS_H
#define COMMANDS_H

#include <stddef.h>

/*
 * Shell commands. Each command receives argc/argv like main() does;
 * argv[0] is the command name.
 */

/* Finds the command named argv[0] and runs it. Unknown commands print
 * an error. */
void run_command(size_t argc, char **argv);

#endif
