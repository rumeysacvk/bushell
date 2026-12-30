#ifndef FS_H
#define FS_H

#include <stddef.h>

/*
 * In-memory file system: data structures and the basic operations that
 * create, destroy and link nodes together.
 */

typedef enum {
	NODE_FILE,
	NODE_DIR,
	NODE_SYMLINK
} NodeType;

/* File content. Shared by every hard link that points to it. */
typedef struct Inode {
	char *content;     /* always '\0'-terminated */
	size_t size;       /* number of bytes in content */
	size_t ref_count;  /* number of nodes pointing to this inode */
} Inode;

typedef struct Directory Directory;

/* One entry inside a directory. */
typedef struct Node {
	char *name;
	NodeType type;
	Directory *parent;
	union {
		Inode *inode;       /* NODE_FILE: regular file / hard link */
		char *target_path;  /* NODE_SYMLINK: path the link points to */
		Directory *dir_ref; /* NODE_DIR: the directory's contents */
	} data;
} Node;

struct Directory {
	char *name;
	Directory *parent;   /* NULL only for the root */
	Node **entries;      /* kept sorted by name */
	size_t entry_count;
};

/* Global shell state. */
extern Directory *root;
extern Directory *cwd;

/* Creation and destruction */
Directory *create_directory(const char *name, Directory *parent);
Node *create_node(const char *name, NodeType type, Directory *parent);
Node *create_file_node(const char *name, Directory *parent);
void free_node(Node *node);
void free_directory(Directory *dir);

/* Inode content and reference counting */
void inode_truncate(Inode *inode);
void inode_append(Inode *inode, const char *data, size_t len);
void inode_release(Inode *inode);

/* Directory entry list */
Node *find_entry(Directory *dir, const char *name);
void add_entry(Directory *dir, Node *node);
void remove_entry(Directory *dir, Node *node);

#endif
