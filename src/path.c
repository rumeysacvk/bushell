#include <stdlib.h>
#include <string.h>

#include "path.h"
#include "util.h"

/* Moves from cur into the child called name. Handles ".", ".." and
 * symbolic links. Returns NULL if the step is impossible. */
static Directory *step_into(Directory *cur, const char *name, int depth)
{
	Node *node;

	if (strcmp(name, ".") == 0)
		return cur;
	if (strcmp(name, "..") == 0)
		return cur->parent ? cur->parent : root;

	node = find_entry(cur, name);
	if (node == NULL)
		return NULL;
	if (node->type == NODE_DIR)
		return node->data.dir_ref;
	if (node->type == NODE_SYMLINK) {
		if (depth >= MAX_SYMLINK_DEPTH)
			return NULL;
		return walk_path(cur, node->data.target_path, depth + 1);
	}
	return NULL;  /* a regular file is not a directory */
}

Directory *walk_path(Directory *start, const char *path, int depth)
{
	char *copy = copy_string(path);
	char *p = copy;
	Directory *cur = (path[0] == '/') ? root : start;

	while (cur != NULL && *p != '\0') {
		char *name;

		while (*p == '/')
			p++;
		if (*p == '\0')
			break;
		name = p;
		while (*p != '\0' && *p != '/')
			p++;
		if (*p == '/')
			*p++ = '\0';

		cur = step_into(cur, name, depth);
	}
	free(copy);
	return cur;
}

Directory *resolve_dir(const char *path)
{
	return walk_path(cwd, path, 0);
}

Directory *resolve_parent_from(Directory *start, const char *path,
			       char **last)
{
	char *copy = copy_string(path);
	size_t len = strlen(copy);
	char *slash;
	Directory *parent;

	/* Trailing slashes are ignored: "docs/" means "docs". */
	while (len > 1 && copy[len - 1] == '/')
		copy[--len] = '\0';

	slash = strrchr(copy, '/');
	if (slash == NULL) {
		parent = start;
		*last = copy_string(copy);
	} else if (slash == copy) {
		parent = root;
		*last = copy_string(slash + 1);
	} else {
		*slash = '\0';
		parent = walk_path(start, copy, 0);
		*last = copy_string(slash + 1);
	}
	free(copy);

	if (parent == NULL) {
		free(*last);
		*last = NULL;
	}
	return parent;
}

Directory *resolve_parent(const char *path, char **last)
{
	return resolve_parent_from(cwd, path, last);
}

int is_special_name(const char *name)
{
	return name[0] == '\0' || strcmp(name, ".") == 0 ||
	       strcmp(name, "..") == 0;
}

Node *lookup_node_from(Directory *start, const char *path)
{
	char *last;
	Directory *parent = resolve_parent_from(start, path, &last);
	Node *node = NULL;

	if (parent == NULL)
		return NULL;
	if (!is_special_name(last))
		node = find_entry(parent, last);
	free(last);
	return node;
}

Node *lookup_node(const char *path)
{
	return lookup_node_from(cwd, path);
}

Node *resolve_file_from(Directory *start, const char *path, int depth)
{
	Node *node = lookup_node_from(start, path);

	if (node == NULL)
		return NULL;
	if (node->type == NODE_FILE)
		return node;
	if (node->type == NODE_SYMLINK && depth < MAX_SYMLINK_DEPTH)
		return resolve_file_from(node->parent, node->data.target_path,
					 depth + 1);
	return NULL;
}

Node *resolve_file(const char *path)
{
	return resolve_file_from(cwd, path, 0);
}

Directory *resolve_destination(const char *path, const char *default_name,
			       char **name)
{
	Directory *dir = resolve_dir(path);

	if (dir != NULL) {
		*name = copy_string(default_name);
		return dir;
	}
	dir = resolve_parent(path, name);
	if (dir != NULL && is_special_name(*name)) {
		free(*name);
		*name = NULL;
		return NULL;
	}
	return dir;
}

int is_inside(Directory *dir, Directory *ancestor)
{
	while (dir != NULL) {
		if (dir == ancestor)
			return 1;
		dir = dir->parent;
	}
	return 0;
}
