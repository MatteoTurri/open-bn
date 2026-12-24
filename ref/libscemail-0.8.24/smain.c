/*
 * Memory, strings, messages and the other small functions of slib.
 */
#line 1 "smain.c"
#include "slib.h"

#include <ctype.h>
#include <unistd.h>

#define MESSAGE_SIZE	1024

/*
 * Memory. Unlike those of GLib, these return NULL when there is no memory.
 */

gpointer s_malloc(gulong size)
{
	return malloc(size);
}

/* Memory filled with zeroes */
gpointer s_malloc0(gulong size)
{
	return calloc(size, 1);
}

gpointer s_realloc(gpointer mem, gulong size)
{
	return realloc(mem, size);
}

void s_free(gpointer mem)
{
	free(mem);
}

/*
 * Strings
 */

gchar *s_strdup(const gchar *str)
{
	gchar *new_str = NULL;
	gint size;

	if (str != NULL) {
		size = strlen(str) + 1;
		new_str = s_malloc(size);
		if (new_str == NULL)
			return NULL;
		memcpy(new_str, str, size);
	}

	return new_str;
}

/* A string of n characters at most */
gchar *s_strndup(const gchar *str, guint n)
{
	gchar *new_str;
	guint len;

	len = strlen(str);
	if (len > n)
		len = n;

	new_str = s_malloc(len + 1);
	if (new_str == NULL)
		return NULL;

	memcpy(new_str, str, len);
	new_str[len] = '\0';

	return new_str;
}

/* Removes the leading spaces, in place */
gchar *s_strchug(gchar *str)
{
	gchar *p;

	for (p = str; isspace(*p); p++)
		;
	memmove(str, p, strlen(p) + 1);

	return str;
}

/* Removes the trailing spaces, in place */
gchar *s_strchomp(gchar *str)
{
	gchar *p;

	p = str + strlen(str);
	while (p > str) {	/* NOTE: bug: spaces alone are kept */
		if (isspace(p[-1])) {
			p--;
		} else {
			*p = '\0';
			break;
		}
	}

	return str;
}

/* To lower case, in place */
void s_strdown(gchar *str)
{
	while (*str != '\0') {
		*str = tolower(*str);
		str++;
	}
}

/* The difference of the first characters that differ, in lower case */
gint s_strcasecmp(const gchar *s1, const gchar *s2)
{
	gint c1, c2;

	while (*s1 != '\0' || *s2 != '\0') {
		c1 = tolower(*s1);
		c2 = tolower(*s2);
		if (c1 != c2)
			return c1 - c2;
		s1++;
		s2++;
	}

	return 0;
}

/* The same, over n characters at most */
gint s_strncasecmp(const gchar *s1, const gchar *s2, guint n)
{
	gint c1, c2;

	while (n != 0 && (*s1 != '\0' || *s2 != '\0')) {
		c1 = tolower(*s1);
		c2 = tolower(*s2);
		if (c1 != c2)
			return c1 - c2;
		s1++;
		s2++;
		n--;
	}

	return 0;
}

/*
 * Messages, on the standard output. The text is cut at MESSAGE_SIZE.
 */

void s_message(const gchar *format, ...)
{
	va_list args;
	gchar buf[MESSAGE_SIZE];

	fputs("Message: ", stdout);

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	fputs(buf, stdout);
}

void s_warning(const gchar *format, ...)
{
	va_list args;
	gchar buf[MESSAGE_SIZE];

	fputs("*** Warning: ", stdout);

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	fputs(buf, stdout);
}

/* Ends the program */
void s_error(const gchar *format, ...)
{
	va_list args;
	gchar buf[MESSAGE_SIZE];

	fputs("*** Error: ", stdout);

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	fputs(buf, stdout);

	exit(1);
}

/*
 * Directories and file names
 */

gchar *s_get_current_dir(void)
{
	gchar buf[PATH_MAX];

	if (getcwd(buf, sizeof(buf)) != NULL)
		return s_strdup(buf);

	return NULL;
}

/* The caller does not free it */
gchar *s_get_home_dir(void)
{
	static gchar *home_dir;

	if (home_dir == NULL)
		home_dir = s_strdup(getenv("HOME"));

	return home_dir;
}

static gchar *s_prgname = NULL;

/* "" until it is set */
gchar *s_get_prgname(void)
{
	return s_prgname ? s_prgname : "";
}

void s_set_prgname(const gchar *prgname)
{
	s_free(s_prgname);
	s_prgname = s_strdup(prgname);
}

/* Points into file_name */
gchar *s_basename(const gchar *file_name)
{
	gchar *base;

	base = strrchr(file_name, G_DIR_SEPARATOR);
	if (base != NULL)
		return base + 1;

	return (gchar *)file_name;
}

/* A new string; "." if there is no directory in file_name */
gchar *s_dirname(const gchar *file_name)
{
	gchar *base;

	base = strrchr(file_name, G_DIR_SEPARATOR);
	if (base != NULL) {
		while (base > file_name && *base == G_DIR_SEPARATOR)
			base--;
		return s_strndup(file_name, base - file_name + 1);
	}

	return s_strdup(".");
}

/* max_tokens is ignored: the whole string is split */
gchar **s_strsplit(const gchar *string, const gchar *delimiter,
		   gint max_tokens)
{
	GSList *list = NULL;
	GSList *cur;
	gchar **str_array;
	const gchar *s = string;
	gchar *p;
	gint delimiter_len;
	gint n;
	gint i;

	delimiter_len = strlen(delimiter);
	while ((p = strstr(s, delimiter)) != NULL) {
		list = s_slist_prepend(list, s_strndup(s, p - s));
		s = p + delimiter_len;
	}
	list = s_slist_prepend(list, s_strdup(s));

	n = s_slist_length(list);
	str_array = s_malloc(sizeof(gchar *) * (n + 1));
	if (str_array == NULL)
		return NULL;

	i = n;
	str_array[i] = NULL;
	if (i > 0) {
		for (cur = list, i--; cur != NULL; cur = cur->next, i--)
			str_array[i] = cur->data;
	}

	s_slist_free(list);

	return str_array;
}

/* Frees the strings and the array */
void s_strfreev(gchar **str_array)
{
	gchar **p;

	for (p = str_array; *p != NULL; p++)
		s_free(*p);
	s_free(str_array);
}

/* The last argument is NULL */
gchar *s_strconcat(const gchar *string1, ...)
{
	va_list args;
	GString *string;
	gchar *arg;
	gchar *str;

	if (string1 == NULL)
		return NULL;

	string = s_string_new(string1);

	va_start(args, string1);
	while ((arg = va_arg(args, gchar *)) != NULL)
		s_string_append(string, arg);
	va_end(args);

	str = string->str;
	s_string_free(string, FALSE);

	return str;
}

/* Cut at MESSAGE_SIZE, like the messages */
gchar *s_strdup_printf(const gchar *format, ...)
{
	va_list args;
	gchar buf[MESSAGE_SIZE];

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	return s_strdup(buf);
}

/*
 * Sorts the elements from left to right, both included
 */
static void s_quick_sort(gchar *base,
			 gint size,
			 gint left,
			 gint right,
			 GCompareFunc func)
{
	gchar *pivot;
	gchar *tmp;
	gint i, j;

	pivot = s_malloc(size);
	memcpy(pivot, base + (left + right) / 2 * size, size);
	i = left;
	j = right;
	tmp = s_malloc(size);

	/* What is before i is not above the pivot, what is after j not below */
	for (;;) {
		while (i < right && func(base + i * size, pivot) < 0)
			i++;
		while (j > left && func(pivot, base + j * size) < 0)
			j--;
		if (i >= j)
			break;

		memcpy(tmp, base + i * size, size);
		memcpy(base + i * size, base + j * size, size);
		memcpy(base + j * size, tmp, size);

		i++;
		j--;
	}

	s_free(tmp);
	s_free(pivot);

	if (left < i - 1)
		s_quick_sort(base, size, left, i - 1, func);
	if (j + 1 < right)
		s_quick_sort(base, size, j + 1, right, func);
}

/* The arguments are those of qsort() */
void s_qsort(gpointer base, gint nmemb, gint size, GCompareFunc func)
{
	g_return_if_fail(base != NULL);
	g_return_if_fail(nmemb > 0);
	g_return_if_fail(func != NULL);

	s_quick_sort(base, size, 0, nmemb - 1, func);
}
