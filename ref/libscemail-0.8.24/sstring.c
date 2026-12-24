/*
 * Strings that grow by themselves.
 */

#include "slib.h"

/* Makes room for len more characters and the terminator */
static void s_string_maybe_expand(GString *string, gint len)
{
	guint size;
	guint alloc;

	alloc = string->alloc;
	if (alloc == 0)
		alloc = 1;
	size = string->len + len + 1;
	while (alloc < size)
		alloc *= 2;

	if (string->alloc < alloc) {
		string->str = s_realloc(string->str, alloc);
		string->alloc = alloc;
	}
}

GString *s_string_new(const gchar *init)
{
	GString *string;

	if (init == NULL)
		init = "";

	string = s_malloc(sizeof(GString));
	string->str = NULL;
	string->len = 0;
	string->alloc = 0;
	s_string_assign(string, init);

	return string;
}

void s_string_free(GString *string, gboolean free_segment)
{
	if (free_segment)
		s_free(string->str);
	s_free(string);
}

GString *s_string_assign(GString *string, const gchar *rval)
{
	gint len;

	if (rval == NULL)
		rval = "";

	len = strlen(rval);
	s_string_maybe_expand(string, len);
	strcpy(string->str, rval);
	string->len = len;

	return string;
}

GString *s_string_truncate(GString *string, gint len)
{
	if (len < string->len) {
		string->str[len] = '\0';
		string->len = len;
	}

	return string;
}

GString *s_string_append(GString *string, const gchar *val)
{
	gint len;

	if (val == NULL)
		return string;

	len = strlen(val);
	s_string_maybe_expand(string, len);
	strcpy(string->str + string->len, val);
	string->len += len;

	return string;
}

GString *s_string_append_c(GString *string, gchar c)
{
	s_string_maybe_expand(string, 1);
	string->str[string->len] = c;
	string->str[string->len + 1] = '\0';
	string->len++;

	return string;
}

GString *s_string_erase(GString *string, gint pos, gint len)
{
	if (pos >= string->len)
		return string;

	if (len > string->len - pos)
		len = string->len - pos;

	memmove(string->str + pos, string->str + pos + len,
		string->len - pos - len + 1);
	string->len -= len;

	return string;
}
