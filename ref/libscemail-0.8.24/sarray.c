/*
 * Arrays of pointers that grow by themselves.
 */

#include "slib.h"

/* Makes room for len more pointers; alloc counts bytes */
static void s_ptr_array_maybe_expand(GPtrArray *array, gint len)
{
	guint size;
	guint alloc;

	alloc = array->alloc;
	if (alloc == 0)
		alloc = sizeof(gpointer);
	size = (array->len + len) * sizeof(gpointer);
	while (alloc < size)
		alloc *= 2;

	if (array->alloc < alloc) {
		array->pdata = s_realloc(array->pdata, alloc);
		array->alloc = alloc;
	}
}

GPtrArray *s_ptr_array_new(void)
{
	GPtrArray *array;

	array = s_malloc(sizeof(GPtrArray));
	if (array == NULL)
		return NULL;

	array->pdata = NULL;
	array->len = 0;
	array->alloc = 0;

	return array;
}

void s_ptr_array_free(GPtrArray *array, gboolean free_segment)
{
	if (free_segment)
		s_free(array->pdata);
	s_free(array);
}

void s_ptr_array_add(GPtrArray *array, gpointer data)
{
	s_ptr_array_maybe_expand(array, 1);
	array->pdata[array->len] = data;
	array->len++;
}
