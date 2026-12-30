#ifndef PATH_H
#define PATH_H

#include "fs.h"

/*
 * Path resolution: turns absolute or relative path strings into
 * directories and nodes, handling ".", ".." and symbolic links.
 */

#define MAX_SYMLINK_DEPTH 16

/* Resolves path (absolute, or relative to start) to a directory,
 * following symlinks. Returns NULL if it is not an existing directory. */
Directory *walk_path(Directory *start, const char *path, int depth);
Directory *resolve_dir(const char *path);

/* Splits path into its parent directory and last component.
 * "a/b/c" -> returns directory "a/b", *last = "c" (malloc'ed).
 * Returns NULL (and *last = NULL) if the parent does not exist. */
Directory *resolve_parent_from(Directory *start, const char *path,
			       char **last);
Directory *resolve_parent(const char *path, char **last);

/* True for "", "." and "..", which cannot name a new entry. */
int is_special_name(const char *name);

/* Returns the node path names, without following a symlink in the last
 * component. NULL if missing or if path is "/", "." or "..". */
Node *lookup_node_from(Directory *start, const char *path);
Node *lookup_node(const char *path);

/* Returns the regular file path names, following symlinks. */
Node *resolve_file_from(Directory *start, const char *path, int depth);
Node *resolve_file(const char *path);

/* Destination for cp, mv and ln: an existing directory (the entry keeps
 * default_name) or parent directory + new name. *name is malloc'ed. */
Directory *resolve_destination(const char *path, const char *default_name,
			       char **name);

/* True if dir is ancestor or lies somewhere inside it. */
int is_inside(Directory *dir, Directory *ancestor);

#endif
