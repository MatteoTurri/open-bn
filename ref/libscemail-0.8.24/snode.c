/*
 * N-ary trees.
 */
#line 1 "snode.c"
#include "slib.h"

/* A tree of one node */
GNode *s_node_new(gpointer data)
{
	GNode *node;

	node = s_malloc(sizeof(GNode));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->next = NULL;
	node->prev = NULL;
	node->parent = NULL;
	node->children = NULL;

	return node;
}

static gboolean s_node_free_func(GNode *node, gpointer data)
{
	s_free(node);
	return FALSE;
}

/* Frees the node and what is below it, not the data */
void s_node_destroy(GNode *node)
{
	g_return_if_fail(node != NULL);

	if (node->parent != NULL)
		s_node_unlink(node);

	s_node_traverse(node, G_POST_ORDER, 0, -1, s_node_free_func, NULL);
}

/* The node becomes a root */
void s_node_unlink(GNode *node)
{
	GNode *next, *prev, *parent;

	g_return_if_fail(node != NULL);

	next = node->next;
	node->next = NULL;
	prev = node->prev;
	node->prev = NULL;
	parent = node->parent;
	node->parent = NULL;

	if (next != NULL)
		next->prev = prev;
	if (prev != NULL)
		prev->next = next;
	if (parent != NULL && parent->children == node)
		parent->children = next;
}

/*
 * Without a sibling the node becomes the last child
 */
GNode *s_node_insert_before(GNode *parent, GNode *sibling, GNode *node)
{
	GNode *cur;
	GNode *prev;

	g_return_val_if_fail(parent != NULL, NULL);
	g_return_val_if_fail(node != NULL, NULL);
	g_return_val_if_fail(node->parent == NULL, NULL);
	g_return_val_if_fail(!sibling || parent == sibling->parent, NULL);

	prev = NULL;
	for (cur = parent->children; cur != NULL && cur != sibling;
	     cur = cur->next)
		prev = cur;

	node->next = cur;
	node->prev = prev;
	node->parent = parent;

	if (prev != NULL)
		prev->next = node;
	else
		parent->children = node;
	if (cur != NULL)
		cur->prev = node;

	return node;
}

/*
 * The number of levels from the root to the node, both included
 */
guint s_node_depth(GNode *node)
{
	guint depth = 0;

	while (node != NULL) {
		depth++;
		node = node->parent;
	}

	return depth;
}

/*
 * The walks stop, and return TRUE, when func returns TRUE. max_depth is the
 * number of levels to visit, -1 for all of them. The flags are ignored: every
 * node is visited, as with G_TRAVERSE_ALL.
 *
 * In post-order nothing of a node is read after func has seen it, so func can
 * free it: that is how s_node_destroy() works.
 */

/*
 * Pre-order: a node, then its children
 */
static gboolean s_node_traverse_pre_order(GNode *node,
					  GTraverseFlags flags,
					  gint max_depth,
					  GNodeTraverseFunc func,
					  gpointer data)
{
	GNode *child;
	GNode *next;

	if (func(node, data) == TRUE)
		return TRUE;

	if (max_depth > 0)
		max_depth--;
	if (max_depth == 0)
		return FALSE;

	for (child = node->children; child != NULL; child = next) {
		next = child->next;
		if (s_node_traverse_pre_order(child, flags, max_depth,
					      func, data) == TRUE)
			return TRUE;
	}

	return FALSE;
}

/*
 * Post-order: the children, then the node
 */
static gboolean s_node_traverse_post_order(GNode *node,
					   GTraverseFlags flags,
					   gint max_depth,
					   GNodeTraverseFunc func,
					   gpointer data)
{
	GNode *child;
	GNode *next;

	if (max_depth > 0)
		max_depth--;

	if (max_depth != 0) {
		for (child = node->children; child != NULL; child = next) {
			next = child->next;
			if (s_node_traverse_post_order(child, flags, max_depth,
						       func, data) == TRUE)
				return TRUE;
		}
	}

	return func(node, data) == TRUE;
}

/* G_IN_ORDER stands for G_PRE_ORDER, and G_LEVEL_ORDER visits nothing */
void s_node_traverse(GNode *root, GTraverseType order, GTraverseFlags flags,
		     gint max_depth, GNodeTraverseFunc func, gpointer data)
{
	g_return_if_fail(func != NULL);

	if (root == NULL)
		return;

	if (order == G_IN_ORDER)
		order = G_PRE_ORDER;

	if (order == G_PRE_ORDER)
		s_node_traverse_pre_order(root, flags, max_depth, func, data);
	else if (order == G_POST_ORDER)
		s_node_traverse_post_order(root, flags, max_depth, func, data);
}

typedef struct
{
	gpointer data;
	GNode *node;
} FindData;

static gboolean s_node_find_func(GNode *node, gpointer data)
{
	FindData *find = data;

	if (node->data == find->data) {
		find->node = node;
		return TRUE;
	}

	return FALSE;
}

/* The order and the flags are ignored: every node, in pre-order */
GNode *s_node_find(GNode *root, GTraverseType order, GTraverseFlags flags,
		   gpointer data)
{
	FindData find;

	g_return_val_if_fail(root != NULL, NULL);

	find.data = data;
	find.node = NULL;
	s_node_traverse(root, G_PRE_ORDER, 0, -1, s_node_find_func, &find);

	return find.node;
}
