/*
 * Singly and doubly linked lists.
 */
#line 1 "slist.c"
#include "slib.h"

/*
 * The functions that change a list return its head, or NULL if there is no
 * memory for the new node
 */
GSList *s_slist_append(GSList *list, gpointer data)
{
	GSList *node;

	node = s_malloc(sizeof(GSList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->next = NULL;

	if (list != NULL) {
		s_slist_last(list)->next = node;
		return list;
	}

	return node;
}

GSList *s_slist_prepend(GSList *list, gpointer data)
{
	GSList *node;

	node = s_malloc(sizeof(GSList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->next = list;

	return node;
}

GSList *s_slist_remove(GSList *list, gpointer data)
{
	GSList *cur;
	GSList *prev = NULL;

	for (cur = list; cur != NULL; cur = cur->next) {
		if (cur->data == data)
			break;
		prev = cur;
	}

	if (cur != NULL) {
		if (prev != NULL)
			prev->next = cur->next;
		else
			list = list->next;
		s_free(cur);
	}

	return list;
}

/* A position after the end appends the node */
GSList *s_slist_insert(GSList *list, gpointer data, gint pos)
{
	GSList *node;
	GSList *prev;
	GSList *next;

	g_return_val_if_fail(pos >= 0, NULL);

	if (list == NULL || pos == 0) {
		prev = NULL;
		next = list;
	} else {
		prev = s_slist_nth(list, pos - 1);
		if (prev == NULL)
			prev = s_slist_last(list);
		next = prev->next;
	}

	node = s_malloc(sizeof(GSList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->next = next;

	if (prev != NULL)
		prev->next = node;
	else
		list = node;

	return list;
}

/* list2 becomes the tail of list1 */
GSList *s_slist_concat(GSList *list1, GSList *list2)
{
	if (list1 == NULL)
		return list2;

	s_slist_last(list1)->next = list2;

	return list1;
}

/* The number of nodes */
gint s_slist_length(GSList *list)
{
	guint length = 0;

	while (list != NULL) {
		length++;
		list = list->next;
	}

	return length;
}

/* NULL only if the list is empty */
GSList *s_slist_last(GSList *list)
{
	while (list != NULL && list->next != NULL)
		list = list->next;

	return list;
}

/* Counts from 0; NULL after the end */
GSList *s_slist_nth(GSList *list, gint n)
{
	while (list != NULL && --n != -1)
		list = list->next;

	return list;
}

/* The first node with this data */
GSList *s_slist_find(GSList *list, gpointer data)
{
	while (list != NULL) {
		if (list->data == data)
			break;
		list = list->next;
	}

	return list;
}

/* The first node for which func(node->data, data) returns 0 */
GSList *s_slist_find_custom(GSList *list, gpointer data, GCompareFunc func)
{
	while (list != NULL) {
		if (func(list->data, data) == 0)
			break;
		list = list->next;
	}

	return list;
}

/*
 * The function of the sort in progress. s_qsort() has no argument for it, so
 * it is kept in a global, and only one sort at a time can run.
 */
GCompareFunc s_slist_compare_func = NULL;

/* a and b point to elements of the array of nodes */
gint s_slist_real_compare_func(gconstpointer a, gconstpointer b)
{
	return s_slist_compare_func((*(GSList **)a)->data, (*(GSList **)b)->data);
}

/*
 * Links the nodes again in the order of func
 */
GSList *s_slist_sort(GSList *list, GCompareFunc func)
{
	GSList **array;
	GSList *cur;
	gint length;
	gint i;

	if (list == NULL)
		return NULL;

	length = s_slist_length(list);
	array = s_malloc(sizeof(GSList *) * length);
	if (array == NULL)
		return NULL;

	for (i = 0, cur = list; cur != NULL; cur = cur->next)
		array[i++] = cur;

	s_slist_compare_func = func;
	s_qsort(array, length, sizeof(GSList *), s_slist_real_compare_func);
	s_slist_compare_func = NULL;

	for (i = 0; i < length - 1; i++)
		array[i]->next = array[i + 1];
	array[i]->next = NULL;

	list = array[0];
	s_free(array);

	return list;
}

/*
 * Frees the nodes, not the data
 */
void s_slist_free(GSList *list)
{
	GSList *next;

	while (list != NULL) {
		next = list->next;
		s_free(list);
		list = next;
	}
}

/*
 * Doubly linked lists: the same functions, and s_list_first()
 */

GList *s_list_append(GList *list, gpointer data)
{
	GList *node;
	GList *last;

	node = s_malloc(sizeof(GList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->prev = NULL;
	node->next = NULL;

	if (list != NULL) {
		last = s_list_last(list);
		last->next = node;
		node->prev = last;
		return list;
	}

	return node;
}

/*
 * Unlike in GLib, the old head does not get the new node as its prev
 */
GList *s_list_prepend(GList *list, gpointer data)
{
	GList *node;

	node = s_malloc(sizeof(GList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->prev = NULL;
	node->next = list;

	return node;
}

/* Removes the first node with this data */
GList *s_list_remove(GList *list, gpointer data)
{
	GList *cur;
	GList *next;
	GList *prev = NULL;

	for (cur = list; cur != NULL; cur = cur->next) {
		if (cur->data == data)
			break;
		prev = cur;
	}

	if (cur != NULL) {
		next = cur->next;
		if (prev != NULL)
			prev->next = next;
		else
			list = next;
		if (next != NULL)
			next->prev = prev;
		s_free(cur);
	}

	return list;
}

/*
 * A position after the end appends the node
 */
GList *s_list_insert(GList *list, gpointer data, gint pos)
{
	GList *node;
	GList *prev;
	GList *next;

	g_return_val_if_fail(pos >= 0, NULL);

	if (list == NULL || pos == 0) {
		prev = NULL;
		next = list;
	} else {
		prev = s_list_nth(list, pos - 1);
		if (prev == NULL)
			prev = s_list_last(list);
		next = prev->next;
	}

	node = s_malloc(sizeof(GList));
	if (node == NULL)
		return NULL;

	node->data = data;
	node->prev = prev;
	node->next = next;

	if (prev != NULL)
		prev->next = node;
	else
		list = node;
	if (next != NULL)
		next->prev = node;

	return list;
}

GList *s_list_concat(GList *list1, GList *list2)
{
	GList *last;

	if (list1 != NULL) {
		last = s_list_last(list1);
		last->next = list2;
		if (list2 != NULL)
			list2->prev = last;
		return list1;
	}

	return list2;
}

gint s_list_length(GList *list)
{
	guint length = 0;

	while (list != NULL) {
		length++;
		list = list->next;
	}

	return length;
}

GList *s_list_first(GList *list)
{
	while (list != NULL && list->prev != NULL)
		list = list->prev;

	return list;
}

GList *s_list_last(GList *list)
{
	while (list != NULL && list->next != NULL)
		list = list->next;

	return list;
}

GList *s_list_nth(GList *list, gint n)
{
	while (list != NULL && --n != -1)
		list = list->next;

	return list;
}

GList *s_list_find(GList *list, gpointer data)
{
	while (list != NULL) {
		if (list->data == data)
			break;
		list = list->next;
	}

	return list;
}

GList *s_list_find_custom(GList *list, gpointer data, GCompareFunc func)
{
	while (list != NULL) {
		if (func(list->data, data) == 0)
			break;
		list = list->next;
	}

	return list;
}

/* The same as s_slist_compare_func */
GCompareFunc s_list_compare_func = NULL;

gint s_list_real_compare_func(gconstpointer a, gconstpointer b)
{
	return s_list_compare_func((*(GList **)a)->data, (*(GList **)b)->data);
}

GList *s_list_sort(GList *list, GCompareFunc func)
{
	GList **array;
	GList *cur;
	gint length;
	gint i;

	if (list == NULL)
		return NULL;

	length = s_list_length(list);
	array = s_malloc(sizeof(GList *) * length);
	if (array == NULL)
		return NULL;

	for (i = 0, cur = list; cur != NULL; cur = cur->next)
		array[i++] = cur;

	s_list_compare_func = func;
	s_qsort(array, length, sizeof(GList *), s_list_real_compare_func);
	s_list_compare_func = NULL;

	array[0]->prev = NULL;
	for (i = 0; i < length - 1; i++) {
		array[i]->next = array[i + 1];
		array[i + 1]->prev = array[i];
	}
	array[i]->next = NULL;

	list = array[0];
	s_free(array);

	return list;
}

void s_list_free(GList *list)
{
	GList *next;

	while (list != NULL) {
		next = list->next;
		s_free(list);
		list = next;
	}
}
