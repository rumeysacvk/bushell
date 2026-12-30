#include <stdlib.h>
#include <string.h>

#include "fs.h"
#include "util.h"

Directory *root = NULL;
Directory *cwd = NULL;

/* Creation */

Directory *create_directory(const char *name, Directory *parent)
{
	Directory *dir = malloc(sizeof(Directory));

	dir->name = copy_string(name);
	dir->parent = parent;
	dir->entries = NULL;
	dir->entry_count = 0;
	return dir;
}

Node *create_node(const char *name, NodeType type, Directory *parent)
{
	Node *node = malloc(sizeof(Node));

	node->name = copy_string(name);
	node->type = type;
	node->parent = parent;
	node->data.inode = NULL;
	return node;
}

Node *create_file_node(const char *name, Directory *parent)
{
	Node *node = create_node(name, NODE_FILE, parent);
	Inode *inode = malloc(sizeof(Inode));

	inode->content = copy_string("");
	inode->size = 0;
	inode->ref_count = 1;
	node->data.inode = inode;
	return node;
}

/* Inode content and reference counting */

void inode_truncate(Inode *inode)
{
	free(inode->content);
	inode->content = copy_string("");
	inode->size = 0;
}

void inode_append(Inode *inode, const char *data, size_t len)
{
	inode->content = realloc(inode->content, inode->size + len + 1);
	memcpy(inode->content + inode->size, data, len);
	inode->size += len;
	inode->content[inode->size] = '\0';
}

/* Drops one reference; the content is freed only when nobody uses it. */
void inode_release(Inode *inode)
{
	inode->ref_count--;
	if (inode->ref_count == 0) {
		free(inode->content);
		free(inode);
	}
}

/* Destruction */

void free_node(Node *node)
{
	if (node->type == NODE_DIR)
		free_directory(node->data.dir_ref);
	else if (node->type == NODE_SYMLINK)
		free(node->data.target_path);
	else
		inode_release(node->data.inode);

	free(node->name);
	free(node);
}

/* Frees the directory and, recursively, everything inside it. */
void free_directory(Directory *dir)
{
	size_t i;

	for (i = 0; i < dir->entry_count; i++)
		free_node(dir->entries[i]);
	free(dir->entries);
	free(dir->name);
	free(dir);
}

/* Directory entry list  */

Node *find_entry(Directory *dir, const char *name)
{
	size_t i;

	for (i = 0; i < dir->entry_count; i++)
		if (strcmp(dir->entries[i]->name, name) == 0)
			return dir->entries[i];
	return NULL;
}

/* Inserts node so that entries stay sorted alphabetically. */
void add_entry(Directory *dir, Node *node)
{
	size_t pos = 0;
	size_t i;

	while (pos < dir->entry_count &&
	       strcmp(dir->entries[pos]->name, node->name) < 0)
		pos++;

	dir->entries = realloc(dir->entries,
			       (dir->entry_count + 1) * sizeof(Node *));
	for (i = dir->entry_count; i > pos; i--)
		dir->entries[i] = dir->entries[i - 1];
	dir->entries[pos] = node;
	dir->entry_count++;
	node->parent = dir;
}

/* Removes node from dir's entry list (does not free it). */
void remove_entry(Directory *dir, Node *node)
{
	size_t i;

	for (i = 0; i < dir->entry_count; i++)
		if (dir->entries[i] == node)
			break;
	if (i == dir->entry_count)
		return;
	for (; i + 1 < dir->entry_count; i++)
		dir->entries[i] = dir->entries[i + 1];
	dir->entry_count--;
}
