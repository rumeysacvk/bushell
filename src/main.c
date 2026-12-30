#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "commands.h"
#include "fs.h"
#include "output.h"
#include "parser.h"
#include "path.h"

#define LINE_BUF_SIZE  1024

/* Redirection */

/* Returns the file that output should be written to, creating it if it
 * does not exist. Returns NULL if that is impossible (missing parent
 * directory, the path names a directory, a dangling symlink, ...). */
static Node *open_redirect_target(const char *path)
{
	Directory *parent;
	char *name;
	Node *node;

	parent = resolve_parent(path, &name);
	if (parent == NULL)
		return NULL;
	if (is_special_name(name)) {
		free(name);
		return NULL;
	}

	node = find_entry(parent, name);
	if (node == NULL) {
		node = create_file_node(name, parent);
		add_entry(parent, node);
	} else if (node->type == NODE_SYMLINK) {
		node = resolve_file_from(parent, node->data.target_path, 1);
	} else if (node->type == NODE_DIR) {
		node = NULL;
	}
	free(name);
	return node;
}

/* Runs a command whose output goes to path. append is 1 for >>. */
static void run_redirected(size_t argc, char **argv, const char *path,
			   int append)
{
	Node *file = open_redirect_target(path);
	Inode *inode;
	char *output;
	size_t output_len;

	if (file == NULL) {
		print_error();
		return;
	}
	inode = file->data.inode;
	if (!append)
		inode_truncate(inode);

	/* Hold an extra reference so the inode survives even if the command
	 * removes the file (e.g. "rm out.txt > out.txt"). */
	inode->ref_count++;

	capture_begin();
	run_command(argc, argv);
	output = capture_end(&output_len);

	inode_append(inode, output, output_len);
	free(output);
	inode_release(inode);
}

/* Line processing */

/* Returns 1 if the shell should exit, 0 otherwise. */
static int process_line(char *line)
{
	TokenList tl;
	size_t argc;
	size_t i;
	const char *target = NULL;
	int append = 0;

	line[strcspn(line, "\r\n")] = '\0';

	if (tokenize(line, &tl) != 0) {
		print_error();
		return 0;
	}
	if (tl.argc == 0) {
		free_tokens(&tl);
		return 0;
	}
	if (strcmp(tl.argv[0], "exit") == 0) {
		free_tokens(&tl);
		return 1;
	}

	/* A redirection must look like: <cmd> [args...] > <file>
	 * i.e. the operator is the second-to-last token. */
	argc = tl.argc;
	for (i = 0; i < tl.argc; i++) {
		if (!tl.is_operator[i])
			continue;
		if (i == 0 || i + 2 != tl.argc || tl.is_operator[i + 1]) {
			print_error();
			free_tokens(&tl);
			return 0;
		}
		append = (strcmp(tl.argv[i], ">>") == 0);
		target = tl.argv[i + 1];
		argc = i;
		break;
	}

	if (target != NULL)
		run_redirected(argc, tl.argv, target, append);
	else
		run_command(argc, tl.argv);

	free_tokens(&tl);
	return 0;
}

int main(void)
{
	char line[LINE_BUF_SIZE];

	root = create_directory("", NULL);
	cwd = root;

	while (1) {
		printf("user@boun: ");
		print_dir_path(cwd);
		printf("$ ");
		fflush(stdout);

		if (!fgets(line, sizeof line, stdin))
			break;
		if (process_line(line))
			break;
	}

	free_directory(root);
	return 0;
}
