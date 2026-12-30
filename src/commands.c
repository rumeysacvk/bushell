#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "commands.h"
#include "fs.h"
#include "output.h"
#include "path.h"
#include "util.h"

/* Navigation and inspection */

static void cmd_pwd(size_t argc, char **argv)
{
	(void)argv;
	if (argc != 1) {
		print_error();
		return;
	}
	print_dir_path(cwd);
	out_str("\n");
}

static void cmd_echo(size_t argc, char **argv)
{
	size_t i;

	for (i = 1; i < argc; i++) {
		if (i > 1)
			out_str(" ");
		out_str(argv[i]);
	}
	out_str("\n");
}

static void cmd_cd(size_t argc, char **argv)
{
	Directory *target;

	if (argc != 2) {
		print_error();
		return;
	}
	target = resolve_dir(argv[1]);
	if (target == NULL) {
		print_error();
		return;
	}
	cwd = target;
}

static void cmd_mkdir(size_t argc, char **argv)
{
	Directory *parent;
	char *name;
	Node *node;

	if (argc != 2) {
		print_error();
		return;
	}
	parent = resolve_parent(argv[1], &name);
	if (parent == NULL) {
		print_error();
		return;
	}
	if (is_special_name(name) || find_entry(parent, name) != NULL) {
		print_error();
		free(name);
		return;
	}

	node = create_node(name, NODE_DIR, parent);
	node->data.dir_ref = create_directory(name, parent);
	add_entry(parent, node);
	free(name);
}

/* Prints a name followed by "/" for directories or "@" for symlinks. */
static void print_decorated_name(Node *node)
{
	out_str(node->name);
	if (node->type == NODE_DIR)
		out_str("/");
	else if (node->type == NODE_SYMLINK)
		out_str("@");
}

static void cmd_ls(size_t argc, char **argv)
{
	int show_all = 0;
	const char *path = NULL;
	Directory *dir;
	int first = 1;
	size_t i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-a") == 0) {
			show_all = 1;
		} else if (argv[i][0] == '-' || path != NULL) {
			print_error();  /* unknown flag or too many paths */
			return;
		} else {
			path = argv[i];
		}
	}

	dir = (path == NULL) ? cwd : resolve_dir(path);
	if (dir == NULL) {
		print_error();
		return;
	}

	if (show_all) {
		out_str("./  ../");
		first = 0;
	}
	for (i = 0; i < dir->entry_count; i++) {
		Node *node = dir->entries[i];

		if (!show_all && node->name[0] == '.')
			continue;
		if (!first)
			out_str(" ");
		print_decorated_name(node);
		first = 0;
	}
	out_str("\n");
}

static void print_tree(Directory *dir, int depth)
{
	size_t i;
	int k;

	for (i = 0; i < dir->entry_count; i++) {
		Node *node = dir->entries[i];

		for (k = 0; k < depth; k++)
			out_str("  ");
		print_decorated_name(node);
		out_str("\n");
		if (node->type == NODE_DIR)  /* symlinks are not followed */
			print_tree(node->data.dir_ref, depth + 1);
	}
}

static void cmd_tree(size_t argc, char **argv)
{
	(void)argv;
	if (argc != 1) {
		print_error();
		return;
	}
	out_str("/\n");
	print_tree(root, 1);
}

/* File contents */

static void cmd_touch(size_t argc, char **argv)
{
	Directory *parent;
	char *name;

	if (argc != 2) {
		print_error();
		return;
	}
	parent = resolve_parent(argv[1], &name);
	if (parent == NULL || is_special_name(name)) {
		print_error();
		free(name);
		return;
	}
	if (find_entry(parent, name) == NULL)
		add_entry(parent, create_file_node(name, parent));
	free(name);
}

static void cmd_cat(size_t argc, char **argv)
{
	Node *file;

	if (argc != 2) {
		print_error();
		return;
	}
	file = resolve_file(argv[1]);
	if (file == NULL) {
		print_error();
		return;
	}
	out_str(file->data.inode->content);
}

static void cmd_du(size_t argc, char **argv)
{
	Node *file;
	char size_text[32];

	if (argc != 2) {
		print_error();
		return;
	}
	file = resolve_file(argv[1]);
	if (file == NULL) {
		print_error();
		return;
	}
	sprintf(size_text, "%lu", (unsigned long)file->data.inode->size);
	out_str(size_text);
	out_str("\t");
	out_str(argv[1]);
	out_str("\n");
}

/* Removing, copying and moving  */

static void cmd_rm(size_t argc, char **argv)
{
	Node *node;

	if (argc != 2) {
		print_error();
		return;
	}
	node = lookup_node(argv[1]);  /* a symlink itself is removed */
	if (node == NULL) {
		print_error();  /* missing, or "/", "." or ".." */
		return;
	}
	if (node->type == NODE_DIR) {
		Directory *dir = node->data.dir_ref;

		/* Only empty directories, and never the one we are standing in. */
		if (dir->entry_count > 0 || is_inside(cwd, dir)) {
			print_error();
			return;
		}
	}
	remove_entry(node->parent, node);
	free_node(node);  /* hard links: frees content only if ref_count hits 0 */
}

static void cmd_cp(size_t argc, char **argv)
{
	Node *src;
	Node *existing;
	Directory *parent;
	char *name;
	Inode *src_inode;

	if (argc != 3) {
		print_error();
		return;
	}
	src = resolve_file(argv[1]);
	if (src == NULL) {
		print_error();  /* missing, or a directory */
		return;
	}
	src_inode = src->data.inode;

	parent = resolve_destination(argv[2], src->name, &name);
	if (parent == NULL) {
		print_error();
		return;
	}

	existing = find_entry(parent, name);
	if (existing == NULL) {
		Node *copy = create_file_node(name, parent);

		inode_append(copy->data.inode, src_inode->content, src_inode->size);
		add_entry(parent, copy);
	} else {
		Node *dest = resolve_file_from(parent, name, 0);

		if (dest == NULL || dest->data.inode == src_inode) {
			print_error();  /* a directory, or the same file */
		} else {
			inode_truncate(dest->data.inode);
			inode_append(dest->data.inode, src_inode->content,
				     src_inode->size);
		}
	}
	free(name);
}

static void cmd_mv(size_t argc, char **argv)
{
	Node *node;
	Node *existing;
	Directory *parent;
	char *name;

	if (argc != 3) {
		print_error();
		return;
	}
	node = lookup_node(argv[1]);
	if (node == NULL) {
		print_error();
		return;
	}

	parent = resolve_destination(argv[2], node->name, &name);
	if (parent == NULL) {
		print_error();
		return;
	}

	/* A directory cannot be moved into itself or its own subtree. */
	if (node->type == NODE_DIR && is_inside(parent, node->data.dir_ref)) {
		print_error();
		free(name);
		return;
	}

	existing = find_entry(parent, name);
	if (existing == node) {
		free(name);  /* moving onto itself: nothing to do */
		return;
	}
	if (existing != NULL) {
		/* Only a non-directory may replace a non-directory. */
		if (existing->type == NODE_DIR || node->type == NODE_DIR) {
			print_error();
			free(name);
			return;
		}
		remove_entry(parent, existing);
		free_node(existing);
	}

	remove_entry(node->parent, node);
	free(node->name);
	node->name = copy_string(name);
	if (node->type == NODE_DIR) {
		Directory *dir = node->data.dir_ref;

		free(dir->name);
		dir->name = copy_string(name);
		dir->parent = parent;
	}
	add_entry(parent, node);  /* also updates node->parent */
	free(name);
}

/* Links */

static void make_hard_link(const char *src_path, const char *dest_path)
{
	Node *src = lookup_node(src_path);
	Directory *parent;
	char *name;
	Node *link;

	if (src == NULL || src->type != NODE_FILE) {
		print_error();  /* only regular files can be hard-linked */
		return;
	}
	parent = resolve_destination(dest_path, src->name, &name);
	if (parent == NULL) {
		print_error();
		return;
	}
	if (find_entry(parent, name) != NULL) {
		print_error();
		free(name);
		return;
	}

	link = create_node(name, NODE_FILE, parent);
	link->data.inode = src->data.inode;  /* share the same inode */
	link->data.inode->ref_count++;
	add_entry(parent, link);
	free(name);
}

static void make_symlink(const char *target_path, const char *link_path)
{
	Directory *parent;
	char *name;
	Node *target;
	Node *link;

	parent = resolve_parent(link_path, &name);
	if (parent == NULL) {
		print_error();
		return;
	}
	if (is_special_name(name) || find_entry(parent, name) != NULL) {
		print_error();
		free(name);
		return;
	}

	/* The target is resolved from the link's directory and must be a
	 * regular file (not a directory and not another link). */
	target = lookup_node_from(parent, target_path);
	if (target == NULL || target->type != NODE_FILE) {
		print_error();
		free(name);
		return;
	}

	link = create_node(name, NODE_SYMLINK, parent);
	link->data.target_path = copy_string(target_path);
	add_entry(parent, link);
	free(name);
}

static void cmd_ln(size_t argc, char **argv)
{
	if (argc == 3 && strcmp(argv[1], "-s") != 0)
		make_hard_link(argv[1], argv[2]);
	else if (argc == 4 && strcmp(argv[1], "-s") == 0)
		make_symlink(argv[2], argv[3]);
	else
		print_error();
}

/* Dispatch */

typedef void (*CommandFn)(size_t argc, char **argv);

static const struct {
	const char *name;
	CommandFn run;
} command_table[] = {
	{ "pwd",   cmd_pwd },
	{ "cd",    cmd_cd },
	{ "ls",    cmd_ls },
	{ "tree",  cmd_tree },
	{ "echo",  cmd_echo },
	{ "cat",   cmd_cat },
	{ "du",    cmd_du },
	{ "mkdir", cmd_mkdir },
	{ "touch", cmd_touch },
	{ "rm",    cmd_rm },
	{ "cp",    cmd_cp },
	{ "mv",    cmd_mv },
	{ "ln",    cmd_ln },
};

void run_command(size_t argc, char **argv)
{
	size_t i;
	size_t count = sizeof(command_table) / sizeof(command_table[0]);

	for (i = 0; i < count; i++) {
		if (strcmp(argv[0], command_table[i].name) == 0) {
			command_table[i].run(argc, argv);
			return;
		}
	}
	print_error();  /* unknown command */
}
