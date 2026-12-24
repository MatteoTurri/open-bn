/*
 * Hash tables with chained nodes. Unlike those of GLib, they never grow.
 */

#include "slib.h"

#define HASH_TABLE_SIZE	1024

guint s_str_hash(gconstpointer key)
{
	const gchar *p = key;
	guint h = *p;

	if (h) {
		for (p += 1; *p != '\0'; p++)
			h = (h << 5) - h + *p;
	}

	return h;
}

gint s_str_equal(gconstpointer a, gconstpointer b)
{
	return strcmp(a, b) == 0;
}

guint s_int_hash(gconstpointer key)
{
	return *(const guint *)key;
}

gint s_int_equal(gconstpointer a, gconstpointer b)
{
	return *(const gint *)a == *(const gint *)b;
}

guint s_direct_hash(gconstpointer key)
{
	return GPOINTER_TO_UINT(key);
}

gint s_direct_equal(gconstpointer a, gconstpointer b)
{
	return a == b;
}

/* A NULL function stands for s_direct_hash() or s_direct_equal() */
GHashTable *s_hash_table_new_with_table_size(GHashFunc hash_func,
					     GCompareFunc key_equal_func,
					     guint size)
{
	GHashTable *table;

	table = s_malloc(sizeof(GHashTable));
	if (table == NULL)
		return NULL;

	table->size = size;
	table->nodes = s_malloc0(sizeof(GHashNode *) * size);
	if (table->nodes == NULL) {
		s_free(table);
		return NULL;
	}

	if (hash_func)
		table->hash_func = hash_func;
	else
		table->hash_func = s_direct_hash;

	if (key_equal_func)
		table->key_equal_func = key_equal_func;
	else
		table->key_equal_func = s_direct_equal;

	return table;
}

GHashTable *s_hash_table_new(GHashFunc hash_func, GCompareFunc key_equal_func)
{
	return s_hash_table_new_with_table_size(hash_func, key_equal_func,
						HASH_TABLE_SIZE);
}

/* Frees the nodes, not the keys and the values */
void s_hash_table_destroy(GHashTable *table)
{
	GHashNode *node;
	GHashNode *next;
	guint i;

	for (i = 0; i < table->size; i++) {
		for (node = table->nodes[i]; node != NULL; node = next) {
			next = node->next;
			s_free(node);
		}
	}

	s_free(table->nodes);
	s_free(table);
}

static GHashNode *s_hash_node_new(gpointer key, gpointer value)
{
	GHashNode *node;

	node = s_malloc(sizeof(GHashNode));
	if (node == NULL)
		return NULL;

	node->key = key;
	node->value = value;
	node->next = NULL;

	return node;
}

/* If the key is there already, only the value is replaced */
void s_hash_table_insert(GHashTable *table, gpointer key, gpointer value)
{
	GHashNode **top;
	GHashNode *node;

	top = &table->nodes[table->hash_func(key) % table->size];
	node = *top;
	if (node == NULL) {
		*top = s_hash_node_new(key, value);
		return;
	}

	for (;;) {
		if (table->key_equal_func(key, node->key)) {
			node->value = value;
			break;
		}
		if (node->next == NULL) {
			node->next = s_hash_node_new(key, value);
			break;
		}
		node = node->next;
	}
}

gpointer s_hash_table_lookup(GHashTable *table, gconstpointer key)
{
	GHashNode *node;

	node = table->nodes[table->hash_func(key) % table->size];
	while (node != NULL) {
		if (table->key_equal_func(key, node->key))
			return node->value;
		node = node->next;
	}

	return NULL;
}

void s_hash_table_foreach(GHashTable *table, GHFunc func, gpointer user_data)
{
	GHashNode *node;
	guint i;

	for (i = 0; i < table->size; i++) {
		for (node = table->nodes[i]; node != NULL; node = node->next)
			func(node->key, node->value, user_data);
	}
}
