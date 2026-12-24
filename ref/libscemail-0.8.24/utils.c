/*
 * Sylpheed -- a GTK+ based, lightweight, and fast e-mail client
 * Copyright (C) 1999-2003 Hiroyuki Yamamoto
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
#line 1 "utils.c"
#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"

#include "slib.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#if (HAVE_WCTYPE_H && HAVE_WCHAR_H)
#  include <wchar.h>
#  include <wctype.h>
#endif
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>

#include "intl.h"
#include "utils.h"
#include "socket.h"
#include "base64.h"

#define BUFFSIZE	8192

extern gboolean debug_mode;

static void hash_free_strings_func(gpointer key, gpointer value, gpointer data);

void list_free_strings(GList *list)
{
	list = s_list_first(list);

	while (list != NULL) {
		s_free(list->data);
		list = list->next;
	}
}

void slist_free_strings(GSList *list)
{
	while (list != NULL) {
		s_free(list->data);
		list = list->next;
	}
}

static void hash_free_strings_func(gpointer key, gpointer value, gpointer data)
{
	s_free(key);
}

void hash_free_strings(GHashTable *table)
{
	s_hash_table_foreach(table, hash_free_strings_func, NULL);
}

static void hash_free_value_mem_func(gpointer key, gpointer value,
				     gpointer data)
{
	s_free(value);
}

void hash_free_value_mem(GHashTable *table)
{
	s_hash_table_foreach(table, hash_free_value_mem_func, NULL);
}






void ptr_array_free_strings(GPtrArray *array)
{
	gint i;
	gchar *str;

	g_return_if_fail(array != NULL);

	for (i = 0; i < array->len; i++) {
		str = g_ptr_array_index(array, i);
		s_free(str);
	}
}

gint to_number(const gchar *nstr)
{
	register const gchar *p;

	if (*nstr == '\0') return -1;

	for (p = nstr; *p != '\0'; p++)
		if (!isdigit(*p)) return -1;

	return atoi(nstr);
}

/* convert integer into string,
   nstr must be not lower than 11 characters length */
gchar *itos_buf(gchar *nstr, gint n)
{
	snprintf(nstr, 11, "%d", n);
	return nstr;
}

/* convert integer into string */
gchar *itos(gint n)
{
	static gchar nstr[11];

	return itos_buf(nstr, n);
}

gchar *to_human_readable(off_t size)
{
	static gchar str[10];

	if (size < 1024)
		snprintf(str, sizeof(str), "%dB", (gint)size);
	else if (size >> 10 < 1024)
		snprintf(str, sizeof(str), "%.1fKB", (gfloat)size / (1 << 10));
	else if (size >> 20 < 1024)
		snprintf(str, sizeof(str), "%.2fMB", (gfloat)size / (1 << 20));
	else
		snprintf(str, sizeof(str), "%.2fGB", (gfloat)size / (1 << 30));

	return str;
}

/* strcmp with NULL-checking */
gint strcmp2(const gchar *s1, const gchar *s2)
{
	if (s1 == NULL || s2 == NULL)
		return -1;
	else
		return strcmp(s1, s2);
}

/* compare paths */
gint path_cmp(const gchar *s1, const gchar *s2)
{
	gint len1, len2;

	if (s1 == NULL || s2 == NULL) return -1;
	if (*s1 == '\0' || *s2 == '\0') return -1;

	len1 = strlen(s1);
	len2 = strlen(s2);

	if (s1[len1 - 1] == G_DIR_SEPARATOR) len1--;
	if (s2[len2 - 1] == G_DIR_SEPARATOR) len2--;

	return strncmp(s1, s2, MAX(len1, len2));
}

/* remove trailing return code */
gchar *strretchomp(gchar *str)
{
	register gchar *s;

	if (!*str) return str;

	for (s = str + strlen(str) - 1;
	     s >= str && (*s == '\n' || *s == '\r');
	     s--)
		*s = '\0';

	return str;
}

/* remove trailing character */
gchar *strtailchomp(gchar *str, gchar tail_char)
{
	register gchar *s;

	if (!*str) return str;
	if (tail_char == '\0') return str;

	for (s = str + strlen(str) - 1; s >= str && *s == tail_char; s--)
		*s = '\0';

	return str;
}

/* remove CR (carriage return) */
gchar *strcrchomp(gchar *str)
{
	register gchar *s;

	if (!*str) return str;

	s = str + strlen(str) - 1;
	if (*s == '\n' && s > str && *(s - 1) == '\r') {
		*(s - 1) = '\n';
		*s = '\0';
	}

	return str;
}

/* Similar to `strstr' but this function ignores the case of both strings.  */
gchar *strcasestr(const gchar *haystack, const gchar *needle)
{
	register size_t haystack_len, needle_len;

	haystack_len = strlen(haystack);
	needle_len   = strlen(needle);

	if (haystack_len < needle_len || needle_len == 0)
		return NULL;

	while (haystack_len >= needle_len) {
		if (!strncasecmp(haystack, needle, needle_len))
			return (gchar *)haystack;
		else {
			haystack++;
			haystack_len--;
		}
	}

	return NULL;
}

/* Copy no more than N characters of SRC to DEST, with NULL terminating.  */
gchar *strncpy2(gchar *dest, const gchar *src, size_t n)
{
	register gchar c;
	gchar *s = dest;

	do {
		if (--n == 0) {
			*dest = '\0';
			return s;
		}
		c = *src++;
		*dest++ = c;
	} while (c != '\0');

	/* don't do zero fill */
	return s;
}

#if !HAVE_ISWALNUM
int iswalnum(wint_t wc)
{
	return isalnum((int)wc);
}
#endif

#if !HAVE_ISWSPACE
int iswspace(wint_t wc)
{
	return isspace((int)wc);
}
#endif

#if !HAVE_TOWLOWER
wint_t towlower(wint_t wc)
{
	if (wc >= L'A' && wc <= L'Z')
		return wc + L'a' - L'A';

	return wc;
}
#endif

#if !HAVE_WCSLEN
size_t wcslen(const wchar_t *s)
{
	size_t len = 0;

	while (*s != L'\0')
		++len, ++s;

	return len;
}
#endif

#if !HAVE_WCSCPY
/* Copy SRC to DEST.  */
wchar_t *wcscpy(wchar_t *dest, const wchar_t *src)
{
	wint_t c;
	wchar_t *s = dest;

	do {
		c = *src++;
		*dest++ = c;
	} while (c != L'\0');

	return s;
}
#endif

#if !HAVE_WCSNCPY
/* Copy no more than N wide-characters of SRC to DEST.  */
wchar_t *wcsncpy (wchar_t *dest, const wchar_t *src, size_t n)
{
	wint_t c;
	wchar_t *s = dest;

	do {
		c = *src++;
		*dest++ = c;
		if (--n == 0)
			return s;
	} while (c != L'\0');

	/* zero fill */
	do
		*dest++ = L'\0';
	while (--n > 0);

	return s;
}
#endif

/* Examine if next block is non-ASCII string */
gboolean is_next_nonascii(const guchar *s)
{
	const guchar *p;

	/* skip head space */
	for (p = s; *p != '\0' && isspace(*p); p++)
		;
	for (; *p != '\0' && !isspace(*p); p++) {
		if (*p > 127 || *p < 32)
			return TRUE;
	}

	return FALSE;
}

gint get_next_word_len(const gchar *s)
{
	gint len = 0;

	for (; *s != '\0' && !isspace(*s); s++, len++)
		;

	return len;
}

/* compare subjects */
gint subject_compare(const gchar *s1, const gchar *s2)
{
	gchar *str1, *str2;
	gint ret;

	if (!s1 || !s2) return -1;
	if (!*s1 || !*s2) return -1;

	str1 = s_strdup(s1);
	if (!str1)
		return -1;
	str2 = s_strdup(s2);
	if (!str2) {
		s_free(str1);
		return -1;
	}

	trim_subject(str1);
	trim_subject(str2);

	if (!*str1 || !*str2)
		ret = -1;
	else
		ret = strcmp(str1, str2);

	s_free(str2);
	s_free(str1);

	return ret;
}

gint subject_compare_for_sort(const gchar *s1, const gchar *s2)
{
	gchar *str1, *str2;
	gint ret;

	if (!s1 || !s2) return -1;

	str1 = s_strdup(s1);
	if (!str1)
		return -1;
	str2 = s_strdup(s2);
	if (!str2) {
		s_free(str1);
		return -1;
	}

	trim_subject_for_sort(str1);
	trim_subject_for_sort(str2);

	ret = strcasecmp(str1, str2);

	s_free(str2);
	s_free(str1);

	return ret;
}

void trim_subject(gchar *str)
{
	gchar *srcp;

	eliminate_parenthesis(str, '[', ']');
	eliminate_parenthesis(str, '(', ')');
	g_strstrip(str);

	while (!strncasecmp(str, "Re:", 3)) {
		srcp = str + 3;
		while (isspace(*srcp)) srcp++;
		memmove(str, srcp, strlen(srcp) + 1);
	}
}

void trim_subject_for_sort(gchar *str)
{
	gchar *srcp;

	g_strstrip(str);

	while (1) {
		if (!strncasecmp(str, "Re:", 3) || !strncasecmp(str, "Fw:", 3))
			srcp = str + 3;
		else if (!strncasecmp(str, "Fwd:", 4))
			srcp = str + 4;
		else
			break;
		while (isspace(*srcp)) srcp++;
		memmove(str, srcp, strlen(srcp) + 1);
	}
}

void eliminate_parenthesis(gchar *str, gchar op, gchar cl)
{
	register gchar *srcp, *destp;
	gint in_brace;

	srcp = destp = str;

	while ((destp = strchr(destp, op))) {
		in_brace = 1;
		srcp = destp + 1;
		while (*srcp) {
			if (*srcp == op)
				in_brace++;
			else if (*srcp == cl)
				in_brace--;
			srcp++;
			if (in_brace == 0)
				break;
		}
		while (isspace(*srcp)) srcp++;
		memmove(destp, srcp, strlen(srcp) + 1);
	}
}

void extract_parenthesis(gchar *str, gchar op, gchar cl)
{
	register gchar *srcp, *destp;
	gint in_brace;

	srcp = destp = str;

	while ((srcp = strchr(destp, op))) {
		if (destp > str)
			*destp++ = ' ';
		memmove(destp, srcp + 1, strlen(srcp));
		in_brace = 1;
		while(*destp) {
			if (*destp == op)
				in_brace++;
			else if (*destp == cl)
				in_brace--;

			if (in_brace == 0)
				break;

			destp++;
		}
	}
	*destp = '\0';
}

void extract_one_parenthesis_with_skip_quote(gchar *str, gchar quote_chr,
					     gchar op, gchar cl)
{
	register gchar *srcp, *destp;
	gint in_brace;
	gboolean in_quote = FALSE;

	srcp = destp = str;

	if ((srcp = strchr_with_skip_quote(destp, quote_chr, op))) {
		memmove(destp, srcp + 1, strlen(srcp));
		in_brace = 1;
		while(*destp) {
			if (*destp == op && !in_quote)
				in_brace++;
			else if (*destp == cl && !in_quote)
				in_brace--;
			else if (*destp == quote_chr)
				in_quote ^= TRUE;

			if (in_brace == 0)
				break;

			destp++;
		}
	}
	*destp = '\0';
}

void extract_parenthesis_with_skip_quote(gchar *str, gchar quote_chr,
					 gchar op, gchar cl)
{
	register gchar *srcp, *destp;
	gint in_brace;
	gboolean in_quote = FALSE;

	srcp = destp = str;

	while ((srcp = strchr_with_skip_quote(destp, quote_chr, op))) {
		if (destp > str)
			*destp++ = ' ';
		memmove(destp, srcp + 1, strlen(srcp));
		in_brace = 1;
		while(*destp) {
			if (*destp == op && !in_quote)
				in_brace++;
			else if (*destp == cl && !in_quote)
				in_brace--;
			else if (*destp == quote_chr)
				in_quote ^= TRUE;

			if (in_brace == 0)
				break;

			destp++;
		}
	}
	*destp = '\0';
}

void eliminate_quote(gchar *str, gchar quote_chr)
{
	register gchar *srcp, *destp;

	srcp = destp = str;

	while ((destp = strchr(destp, quote_chr))) {
		if ((srcp = strchr(destp + 1, quote_chr))) {
			srcp++;
			while (isspace(*srcp)) srcp++;
			memmove(destp, srcp, strlen(srcp) + 1);
		} else {
			*destp = '\0';
			break;
		}
	}
}

void extract_quote(gchar *str, gchar quote_chr)
{
	register gchar *p;

	if ((str = strchr(str, quote_chr))) {
		if ((p = strchr(str + 1, quote_chr))) {
			*p = '\0';
			memmove(str, str + 1, p - str);
		}
	}
}

void eliminate_address_comment(gchar *str)
{
	register gchar *srcp, *destp;
	gint in_brace;

	srcp = destp = str;

	while ((destp = strchr(destp, '"'))) {
		if ((srcp = strchr(destp + 1, '"'))) {
			srcp++;
			if (*srcp == '@') {
				destp = srcp + 1;
			} else {
				while (isspace(*srcp)) srcp++;
				memmove(destp, srcp, strlen(srcp) + 1);
			}
		} else {
			*destp = '\0';
			break;
		}
	}

	srcp = destp = str;

	while ((destp = strchr_with_skip_quote(destp, '"', '('))) {
		in_brace = 1;
		srcp = destp + 1;
		while (*srcp) {
			if (*srcp == '(')
				in_brace++;
			else if (*srcp == ')')
				in_brace--;
			srcp++;
			if (in_brace == 0)
				break;
		}
		while (isspace(*srcp)) srcp++;
		memmove(destp, srcp, strlen(srcp) + 1);
	}
}

gchar *strchr_with_skip_quote(const gchar *str, gint quote_chr, gint c)
{
	gboolean in_quote = FALSE;

	while (*str) {
		if (*str == c && !in_quote)
			return (gchar *)str;
		if (*str == quote_chr)
			in_quote ^= TRUE;
		str++;
	}

	return NULL;
}

gchar *strrchr_with_skip_quote(const gchar *str, gint quote_chr, gint c)
{
	gboolean in_quote = FALSE;
	const gchar *p;

	p = str + strlen(str) - 1;
	while (p >= str) {
		if (*p == c && !in_quote)
			return (gchar *)p;
		if (*p == quote_chr)
			in_quote ^= TRUE;
		p--;
	}

	return NULL;
}

void extract_address(gchar *str)
{
	eliminate_address_comment(str);
	if (strchr_with_skip_quote(str, '"', '<'))
		extract_parenthesis_with_skip_quote(str, '"', '<', '>');
	g_strstrip(str);
}

GSList *address_list_append(GSList *addr_list, const gchar *str)
{
	gchar *work;
	gchar *workp;

	if (!str) return addr_list;

	work = s_strdup(str);
	if (!work) return addr_list;

	eliminate_address_comment(work);
	workp = work;

	while (workp && *workp) {
		gchar *p, *next;

		if ((p = strchr_with_skip_quote(workp, '"', ','))) {
			*p = '\0';
			next = p + 1;
		} else
			next = NULL;

		if (strchr_with_skip_quote(workp, '"', '<'))
			extract_parenthesis_with_skip_quote
				(workp, '"', '<', '>');

		g_strstrip(workp);
		if (*workp)
			addr_list = s_slist_append(addr_list, s_strdup(workp));

		workp = next;
	}

	s_free(work);

	return addr_list;
}

GSList *references_list_append(GSList *msgid_list, const gchar *str)
{
	const gchar *strp;

	if (!str) return msgid_list;
	strp = str;

	while (strp && *strp) {
		const gchar *start, *end;
		gchar *msgid;

		if ((start = strchr(strp, '<')) != NULL) {
			end = strchr(start + 1, '>');
			if (!end) break;
		} else
			break;

		msgid = s_strndup(start + 1, end - start - 1);
		g_strstrip(msgid);
		if (*msgid)
			msgid_list = s_slist_append(msgid_list, msgid);
		else
			s_free(msgid);

		strp = end + 1;
	}

	return msgid_list;
}

















































































































GList *add_history(GList *list, const gchar *str)
{
	GList *old;

	g_return_val_if_fail(str != NULL, list);

	old = s_list_find_custom(list, (gpointer)str, (GCompareFunc)strcmp2);
	if (old) {
		s_free(old->data);
		list = s_list_remove(list, old->data);
	} else if (s_list_length(list) >= MAX_HISTORY_SIZE) {
		GList *last;

		last = s_list_last(list);
		if (last) {
			s_free(last->data);
			s_list_remove(list, last->data);
		}
	}

	list = s_list_prepend(list, s_strdup(str));

	return list;
}

void remove_return(gchar *str)
{
	register gchar *p = str;

	while (*p) {
		if (*p == '\n' || *p == '\r')
			memmove(p, p + 1, strlen(p));
		else
			p++;
	}
}

void remove_space(gchar *str)
{
	register gchar *p = str;
	register gint spc;

	while (*p) {
		spc = 0;
		while (isspace(*(p + spc)))
			spc++;
		if (spc)
			memmove(p, p + spc, strlen(p + spc) + 1);
		else
			p++;
	}
}

void unfold_line(gchar *str)
{
	register gchar *p = str;
	register gint spc;

	while (*p) {
		if (*p == '\n' || *p == '\r') {
			*p++ = ' ';
			spc = 0;
			while (isspace(*(p + spc)))
				spc++;
			if (spc)
				memmove(p, p + spc, strlen(p + spc) + 1);
		} else
			p++;
	}
}

void subst_char(gchar *str, gchar orig, gchar subst)
{
	register gchar *p = str;

	while (*p) {
		if (*p == orig)
			*p = subst;
		p++;
	}
}

void subst_chars(gchar *str, gchar *orig, gchar subst)
{
	register gchar *p = str;

	while (*p) {
		if (strchr(orig, *p) != NULL)
			*p = subst;
		p++;
	}
}

void subst_for_filename(gchar *str)
{
	subst_chars(str, " \t\r\n\"/\\", '_');
}

gboolean is_header_line(const gchar *str)
{
	if (str[0] == ':') return FALSE;

	while (*str != '\0' && *str != ' ') {
		if (*str == ':')
			return TRUE;
		str++;
	}

	return FALSE;
}

gboolean is_ascii_str(const guchar *str)
{
	while (*str != '\0') {
		if (*str != '\t' && *str != ' ' &&
		    *str != '\r' && *str != '\n' &&
		    (*str < 32 || *str >= 127))
			return FALSE;
		str++;
	}

	return TRUE;
}

gint get_quote_level(const gchar *str)
{
	const gchar *first_pos;
	const gchar *last_pos;
	const gchar *p = str;
	gint quote_level = -1;

	/* speed up line processing by only searching to the last '>' */
	if ((first_pos = strchr(str, '>')) != NULL) {
		/* skip a line if it contains a '<' before the initial '>' */
		if (memchr(str, '<', first_pos - str) != NULL)
			return -1;
		last_pos = strrchr(first_pos, '>');
	} else
		return -1;

	while (p <= last_pos) {
		while (p < last_pos) {
			if (isspace(*p))
				p++;
			else
				break;
		}

		if (*p == '>')
			quote_level++;
		else if (*p != '-' && !isspace(*p) && p <= last_pos) {
			/* any characters are allowed except '-' and space */
			while (*p != '-' && *p != '>' && !isspace(*p) &&
			       p < last_pos)
				p++;
			if (*p == '>')
				quote_level++;
			else
				break;
		}

		p++;
	}

	return quote_level;
}

gchar *strstr_with_skip_quote(const gchar *haystack, const gchar *needle)
{
	register guint haystack_len, needle_len;
	gboolean in_squote = FALSE, in_dquote = FALSE;

	haystack_len = strlen(haystack);
	needle_len   = strlen(needle);

	if (haystack_len < needle_len || needle_len == 0)
		return NULL;

	while (haystack_len >= needle_len) {
		if (!in_squote && !in_dquote &&
		    !strncmp(haystack, needle, needle_len))
			return (gchar *)haystack;

		/* 'foo"bar"' -> foo"bar"
		   "foo'bar'" -> foo'bar' */
		if (*haystack == '\'') {
			if (in_squote)
				in_squote = FALSE;
			else if (!in_dquote)
				in_squote = TRUE;
		} else if (*haystack == '\"') {
			if (in_dquote)
				in_dquote = FALSE;
			else if (!in_squote)
				in_dquote = TRUE;
		}

		haystack++;
		haystack_len--;
	}

	return NULL;
}

gchar *strchr_parenthesis_close(const gchar *str, gchar op, gchar cl)
{
	const gchar *p;
	gchar quote_chr = '"';
	gint in_brace;
	gboolean in_quote = FALSE;

	p = str;

	if ((p = strchr_with_skip_quote(p, quote_chr, op))) {
		p++;
		in_brace = 1;
		while (*p) {
			if (*p == op && !in_quote)
				in_brace++;
			else if (*p == cl && !in_quote)
				in_brace--;
			else if (*p == quote_chr)
				in_quote ^= TRUE;

			if (in_brace == 0)
				return (gchar *)p;

			p++;
		}
	}

	return NULL;
}

gchar **strsplit_parenthesis(const gchar *str, gchar op, gchar cl,
			     gint max_tokens)
{
	GSList *string_list = NULL, *slist;
	gchar **str_array;
	const gchar *s_op, *s_cl;
	guint i, n = 1;

	g_return_val_if_fail(str != NULL, NULL);

	if (max_tokens < 1)
		max_tokens = G_MAXINT;

	s_op = strchr_with_skip_quote(str, '"', op);
	if (!s_op) return NULL;
	str = s_op;
	s_cl = strchr_parenthesis_close(str, op, cl);
	if (s_cl) {
		do {
			guint len;
			gchar *new_string;

			str++;
			len = s_cl - str;
			new_string = g_new(gchar, len + 1);
			strncpy(new_string, str, len);
			new_string[len] = 0;
			string_list = s_slist_prepend(string_list, new_string);
			n++;
			str = s_cl + 1;

			while (*str && isspace(*str)) str++;
			if (*str != op) {
				string_list = s_slist_prepend(string_list,
							      s_strdup(""));
				n++;
				s_op = strchr_with_skip_quote(str, '"', op);
				if (!--max_tokens || !s_op) break;
				str = s_op;
			} else
				s_op = str;
			s_cl = strchr_parenthesis_close(str, op, cl);
		} while (--max_tokens && s_cl);
	}

	str_array = g_new(gchar*, n);

	i = n - 1;

	str_array[i--] = NULL;
	for (slist = string_list; slist; slist = slist->next)
		str_array[i--] = slist->data;

	s_slist_free(string_list);

	return str_array;
}

gchar **strsplit_with_quote(const gchar *str, const gchar *delim,
			    gint max_tokens)
{
	GSList *string_list = NULL, *slist;
	gchar **str_array, *s, *new_str;
	guint i, n = 1, len;

	g_return_val_if_fail(str != NULL, NULL);
	g_return_val_if_fail(delim != NULL, NULL);

	if (max_tokens < 1)
		max_tokens = G_MAXINT;

	s = strstr_with_skip_quote(str, delim);
	if (s) {
		guint delimiter_len = strlen(delim);

		do {
			len = s - str;
			new_str = s_strndup(str, len);

			if (new_str[0] == '\'' || new_str[0] == '\"') {
				if (new_str[len - 1] == new_str[0]) {
					new_str[len - 1] = '\0';
					memmove(new_str, new_str + 1, len - 1);
				}
			}
			string_list = s_slist_prepend(string_list, new_str);
			n++;
			str = s + delimiter_len;
			s = strstr_with_skip_quote(str, delim);
		} while (--max_tokens && s);
	}

	if (*str) {
		new_str = s_strdup(str);
		if (new_str[0] == '\'' || new_str[0] == '\"') {
			len = strlen(str);
			if (new_str[len - 1] == new_str[0]) {
				new_str[len - 1] = '\0';
				memmove(new_str, new_str + 1, len - 1);
			}
		}
		string_list = s_slist_prepend(string_list, new_str);
		n++;
	}

	str_array = g_new(gchar*, n);

	i = n - 1;

	str_array[i--] = NULL;
	for (slist = string_list; slist; slist = slist->next)
		str_array[i--] = slist->data;

	s_slist_free(string_list);

	return str_array;
}

gchar *trim_string(const gchar *str, gint len)
{
	const gchar *p = str;
	gint mb_len;
	gchar *new_str;
	gchar *ret;
	gint new_len = 0;

	if (!str) return NULL;
	if (strlen(str) <= len)
		return s_strdup(str);

	while (*p != '\0') {
		mb_len = mblen(p, MB_LEN_MAX);
		if (mb_len == 0)
			break;
		else if (mb_len < 0)
			return s_strdup(str);
		else if (new_len + mb_len > len)
			break;
		else
			new_len += mb_len;
		p += mb_len;
	}

	new_str = s_strndup(str, new_len);
	ret = s_strconcat(new_str, "...", NULL);
	s_free(new_str);

	return ret;
}

#define HEX_TO_INT(val, hex) \
{ \
	gchar c = hex; \
 \
	if ('0' <= c && c <= '9') { \
		val = c - '0'; \
	} else if ('a' <= c && c <= 'f') { \
		val = c - 'a' + 10; \
	} else if ('A' <= c && c <= 'F') { \
		val = c - 'A' + 10; \
	} else { \
		val = 0; \
	} \
}

/* Converts two-digit hexadecimal to decimal. Used for unescaping escaped
 * characters.
 */
static gint axtoi(const gchar *hex_str)
{
	gint hi, lo;

	HEX_TO_INT(hi, hex_str[0]);
	HEX_TO_INT(lo, hex_str[1]);

	return (hi << 4) + lo;
}

/* Decodes URL-Encoded strings (i.e. strings in which spaces are replaced by
 * plusses, and escape characters are used)
 */
void decode_uri(gchar *decoded_uri, const gchar *encoded_uri)
{
	gchar *dec = decoded_uri;
	const gchar *enc = encoded_uri;

	while (*enc) {
		if (*enc == '%') {
			enc++;
			if (isxdigit(enc[0]) && isxdigit(enc[1])) {
				*dec = axtoi(enc);
				dec++;
				enc += 2;
			}
		} else {
			if (*enc == '+')
				*dec = ' ';
			else
				*dec = *enc;
			dec++;
			enc++;
		}
	}

	*dec = '\0';
}


#define MAX_ENCRYPTED_LEN	172	/* base64 of 129 bytes */
/* XORed with the passwords; all zeros, which change nothing, until it is set */
static guchar encrypt_code[ENCRYPT_CODE_LEN] = {0};
static gchar *home_dir = NULL;
static gchar *dir_prefix = NULL;

void scemail_set_encrypt_code(const guchar *code)
{
	memcpy(encrypt_code, code, ENCRYPT_CODE_LEN);
}

/* XORs the first ENCRYPT_CODE_LEN characters with the code, then base64 */
void encrypt_string(gchar *out, const gchar *in)
{
	gchar *buf;
	gint len;
	gint i;

	buf = s_strdup(in);
	len = strlen(in);
	for (i = 0; i < ENCRYPT_CODE_LEN && i < len; i++)
		buf[i] ^= encrypt_code[i];
	base64_encode(out, buf, len);
	s_free(buf);
}

/* Returns -1 if in is too long, -2 if an XORed character is not printable */
gint decrypt_string(gchar *out, const gchar *in)
{
	gint len;
	gint i;
	gint ret = 0;

	if (strlen(in) > MAX_ENCRYPTED_LEN)
		return -1;

	len = base64_decode(out, in, -1);
	for (i = 0; i < ENCRYPT_CODE_LEN && i < len; i++) {
		out[i] ^= encrypt_code[i];
		if (out[i] < 0x20 || out[i] > 0x7e)
			ret = -2;
	}
	out[len] = '\0';

	return ret;
}

void set_home_dir(const gchar *dir)
{
	s_free(home_dir);
	if (dir)
		home_dir = s_strdup(dir);
	else
		home_dir = NULL;
}

void set_dir_prefix(const gchar *prefix)
{
	s_free(dir_prefix);
	if (prefix)
		dir_prefix = s_strdup(prefix);
	else
		dir_prefix = NULL;
}

gchar *get_home_dir(void)
{
	if (home_dir)
		return home_dir;

	return s_get_home_dir();
}

gchar *get_dir_prefix(void)
{
	return dir_prefix;
}

gchar *get_rc_dir(void)
{
	static gchar *rc_dir = NULL;

	if (!rc_dir)
		rc_dir = s_strconcat(get_home_dir(), G_DIR_SEPARATOR_S,
				     RC_DIR, NULL);

	return rc_dir;
}

gchar *get_imap_cache_dir(void)
{
	static gchar *imap_cache_dir = NULL;

	if (!imap_cache_dir)
		imap_cache_dir = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S,
					     IMAP_CACHE_DIR, NULL);

	return imap_cache_dir;
}

gchar *get_mime_tmp_dir(void)
{
	static gchar *mime_tmp_dir = NULL;

	if (!mime_tmp_dir)
		mime_tmp_dir = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S,
					   MIME_TMP_DIR, NULL);

	return mime_tmp_dir;
}

gchar *get_tmp_dir(void)
{
	static gchar *tmp_dir = NULL;

	if (!tmp_dir)
		tmp_dir = s_strconcat(get_rc_dir(), G_DIR_SEPARATOR_S,
				      TMP_DIR, NULL);

	return tmp_dir;
}

gchar *get_tmp_file(void)
{
	gchar *tmp_file;
	static guint32 id = 0;

	tmp_file = s_strdup_printf("%s%ctmpfile.%08x",
				   get_tmp_dir(), G_DIR_SEPARATOR, id++);

	return tmp_file;
}

gchar *get_domain_name(void)
{
	static gchar *domain_name = NULL;

	if (!domain_name) {
		gchar buf[128] = "";
		struct hostent *hp;

		if (gethostname(buf, sizeof(buf)) < 0) {
			perror("gethostname");
			domain_name = "unknown";
		} else {
			buf[sizeof(buf) - 1] = '\0';
			if ((hp = my_gethostbyname(buf)) == NULL) {
				perror("gethostbyname");
				domain_name = s_strdup(buf);
			} else {
				domain_name = s_strdup(hp->h_name);
			}
		}

		debug_print("domain name = %s\n", domain_name);
	}

	return domain_name;
}

off_t get_file_size(const gchar *file)
{
	PFSStat s;

	if (pfs_stat(file, &s) < 0) {
		FILE_OP_ERROR(file, "stat");
		return -1;
	}

	return s.size;
}

off_t get_file_size_as_crlf(const gchar *file)
{
	PFSFile *fp;
	off_t size = 0;
	gchar buf[BUFFSIZE];

	if ((fp = pfs_fopen(file, "rb")) == NULL) {
		FILE_OP_ERROR(file, "fopen");
		return -1;
	}

	while (pfs_fgets(buf, sizeof(buf), fp) != NULL) {
		strretchomp(buf);
		size += strlen(buf) + 2;
	}

	if (pfs_ferror(fp)) {
		FILE_OP_ERROR(file, "fgets");
		size = -1;
	}

	pfs_fclose(fp);

	return size;
}

off_t get_left_file_size(PFSFile *fp)
{
	glong pos;
	glong end;
	off_t size;

	if ((pos = pfs_ftell(fp)) < 0) {
		perror("ftell");
		return -1;
	}
	if (pfs_fseek(fp, 0L, SEEK_END) < 0) {
		perror("fseek");
		return -1;
	}
	if ((end = pfs_ftell(fp)) < 0) {
		perror("fseek");
		return -1;
	}
	size = end - pos;
	if (pfs_fseek(fp, pos, SEEK_SET) < 0) {
		perror("fseek");
		return -1;
	}

	return size;
}

gboolean file_exist(const gchar *file, gboolean allow_fifo)
{
	PFSStat s;

	if (file == NULL)
		return FALSE;

	if (pfs_stat(file, &s) < 0) {
		if (ENOENT != errno) FILE_OP_ERROR(file, "stat");
		return FALSE;
	}

	return PFS_ISREG(s.mode);
}

gboolean is_dir_exist(const gchar *dir)
{
	PFSStat s;

	if (dir == NULL)
		return FALSE;

	if (pfs_stat(dir, &s) < 0) {
		if (ENOENT != errno) FILE_OP_ERROR(dir, "stat");
		return FALSE;
	}

	if (PFS_ISDIR(s.mode))
		return TRUE;

	return FALSE;
}

gboolean is_file_entry_exist(const gchar *file)
{
	PFSStat s;

	if (file == NULL)
		return FALSE;

	if (pfs_stat(file, &s) < 0) {
		if (ENOENT != errno) FILE_OP_ERROR(file, "stat");
		return FALSE;
	}

	return TRUE;
}

/* Returns the directory of the process, not that of pfs_chdir(), with the prefix if it has no device */
gchar *get_current_dir(void)
{
	gchar *dir;
	gchar *path;

	dir = s_get_current_dir();

	if (PFS_HAS_DEVICE(dir))
		return dir;

	if (dir_prefix) {
		path = s_strconcat(dir_prefix, dir, NULL);
		s_free(dir);
		dir = path;
	}

	return dir;
}

gint change_dir(const gchar *dir)
{
	gchar *prevdir = NULL;

	if (debug_mode)
		prevdir = get_current_dir();

	if (pfs_chdir(dir) < 0) {
		FILE_OP_ERROR(dir, "chdir");
		if (debug_mode) s_free(prevdir);
		return -1;
	} else if (debug_mode) {
		gchar *cwd;

		cwd = get_current_dir();
		if (strcmp(prevdir, cwd) != 0)
			printf("current dir: %s\n", cwd);
		s_free(cwd);
		s_free(prevdir);
	}

	return 0;
}

gint make_dir(const gchar *dir)
{
	if (pfs_mkdir(dir, S_IRWXU) < 0) {
		FILE_OP_ERROR(dir, "mkdir");
		return -1;
	}
	if (chmod(dir, S_IRWXU) < 0)
		FILE_OP_ERROR(dir, "chmod");

	return 0;
}

gint make_dir_hier(const gchar *dir)
{
	gchar *parent_dir;
	const gchar *p;

	for (p = dir; (p = strchr(p, G_DIR_SEPARATOR)) != NULL; p++) {
		parent_dir = s_strndup(dir, p - dir);
		if (*parent_dir != '\0') {
			if (!is_dir_exist(parent_dir)) {
				if (make_dir(parent_dir) < 0) {
					s_free(parent_dir);
					return -1;
				}
			}
		}
		s_free(parent_dir);
	}

	if (!is_dir_exist(dir)) {
		if (make_dir(dir) < 0)
			return -1;
	}

	return 0;
}

gint remove_all_files(const gchar *dir)
{
	PFSDir *dp;
	gchar *d;
	gchar *prev_dir;

	prev_dir = get_current_dir();

	if (pfs_chdir(dir) < 0) {
		FILE_OP_ERROR(dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	if ((dp = pfs_opendir(".")) == NULL) {
		FILE_OP_ERROR(dir, "opendir");
		s_free(prev_dir);
		return -1;
	}

	while ((d = pfs_readdir(dp)) != NULL) {
		if (!strcmp(d, ".") ||
		    !strcmp(d, ".."))
			continue;

		if (pfs_unlink(d) < 0)
			FILE_OP_ERROR(d, "unlink");
	}

	pfs_closedir(dp);

	if (pfs_chdir(prev_dir) < 0) {
		FILE_OP_ERROR(prev_dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	s_free(prev_dir);

	return 0;
}

gint remove_numbered_files(const gchar *dir, guint first, guint last)
{
	PFSDir *dp;
	gchar *d;
	gchar *prev_dir;
	gint fileno;

	prev_dir = get_current_dir();

	if (pfs_chdir(dir) < 0) {
		FILE_OP_ERROR(dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	if ((dp = pfs_opendir(".")) == NULL) {
		FILE_OP_ERROR(dir, "opendir");
		s_free(prev_dir);
		return -1;
	}

	while ((d = pfs_readdir(dp)) != NULL) {
		fileno = to_number(d);
		if (fileno >= 0 && first <= fileno && fileno <= last) {
			if (is_dir_exist(d))
				continue;
			if (pfs_unlink(d) < 0)
				FILE_OP_ERROR(d, "unlink");
		}
	}

	pfs_closedir(dp);

	if (pfs_chdir(prev_dir) < 0) {
		FILE_OP_ERROR(prev_dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	s_free(prev_dir);

	return 0;
}

gint remove_all_numbered_files(const gchar *dir)
{
	return remove_numbered_files(dir, 0, UINT_MAX);
}

gint remove_expired_files(const gchar *dir, guint hours)
{
	PFSDir *dp;
	gchar *d;
	PFSStat s;
	gchar *prev_dir;
	gint fileno;
	time_t mtime, now, expire_time;

	prev_dir = get_current_dir();

	if (pfs_chdir(dir) < 0) {
		FILE_OP_ERROR(dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	if ((dp = pfs_opendir(".")) == NULL) {
		FILE_OP_ERROR(dir, "opendir");
		s_free(prev_dir);
		return -1;
	}

	now = get_current_time();
	expire_time = hours * 60 * 60;

	while ((d = pfs_readdir(dp)) != NULL) {
		fileno = to_number(d);
		if (fileno >= 0) {
			if (pfs_stat(d, &s) < 0) {
				FILE_OP_ERROR(d, "stat");
				continue;
			}
			if (PFS_ISDIR(s.mode))
				continue;
			mtime = MAX(s.mtime, s.atime);
			if (now - mtime > expire_time) {
				if (pfs_unlink(d) < 0)
					FILE_OP_ERROR(d, "unlink");
			}
		}
	}

	pfs_closedir(dp);

	if (pfs_chdir(prev_dir) < 0) {
		FILE_OP_ERROR(prev_dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	s_free(prev_dir);

	return 0;
}

gint remove_dir_recursive(const gchar *dir)
{
	PFSStat s;
	PFSDir *dp;
	gchar *d;
	gchar *prev_dir;

	/* printf("dir = %s\n", dir); */

	if (pfs_stat(dir, &s) < 0) {
		FILE_OP_ERROR(dir, "stat");
		if (ENOENT == errno) return 0;
		return -1;
	}

	if (!PFS_ISDIR(s.mode)) {
		if (pfs_unlink(dir) < 0) {
			FILE_OP_ERROR(dir, "unlink");
			return -1;
		}

		return 0;
	}

	prev_dir = get_current_dir();
	/* printf("prev_dir = %s\n", prev_dir); */

	if (!path_cmp(prev_dir, dir)) {
		s_free(prev_dir);
		if (pfs_chdir("..") < 0) {
			FILE_OP_ERROR(dir, "chdir");
			return -1;
		}
		prev_dir = get_current_dir();
	}

	if (pfs_chdir(dir) < 0) {
		FILE_OP_ERROR(dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	if ((dp = pfs_opendir(".")) == NULL) {
		FILE_OP_ERROR(dir, "opendir");
		pfs_chdir(prev_dir);
		s_free(prev_dir);
		return -1;
	}

	/* remove all files in the directory */
	while ((d = pfs_readdir(dp)) != NULL) {
		if (!strcmp(d, ".") ||
		    !strcmp(d, ".."))
			continue;

		if (pfs_stat(d, &s) < 0) {
			FILE_OP_ERROR(d, "stat");
			continue;
		}

		/* printf("removing %s\n", d); */

		if (PFS_ISDIR(s.mode)) {
			if (remove_dir_recursive(d) < 0) {
				s_warning("can't remove directory\n");
				return -1;
			}
		} else {
			if (pfs_unlink(d) < 0)
				FILE_OP_ERROR(d, "unlink");
		}
	}

	pfs_closedir(dp);

	if (pfs_chdir(prev_dir) < 0) {
		FILE_OP_ERROR(prev_dir, "chdir");
		s_free(prev_dir);
		return -1;
	}

	s_free(prev_dir);

	if (pfs_rmdir(dir) < 0) {
		FILE_OP_ERROR(dir, "rmdir");
		return -1;
	}

	return 0;
}

gint copy_file(const gchar *src, const gchar *dest, gboolean keep_backup)
{
	PFSFile *src_fp, *dest_fp;
	gint n_read;
	gchar buf[BUFSIZ];
	gchar *dest_bak = NULL;
	gboolean err = FALSE;

	if (pfs_alloc(get_file_size(src)) < 0) {
		s_warning("can't allocate free disk space.\n");
		return -1;
	}

	if ((src_fp = pfs_fopen(src, "rb")) == NULL) {
		FILE_OP_ERROR(src, "fopen");
		return -1;
	}
	if (is_file_exist(dest)) {
		dest_bak = s_strconcat(dest, ".bak", NULL);
		if (pfs_rename(dest, dest_bak) < 0) {
			FILE_OP_ERROR(dest, "rename");
			pfs_fclose(src_fp);
			s_free(dest_bak);
			return -1;
		}
	}

	if ((dest_fp = pfs_fopen(dest, "wb")) == NULL) {
		FILE_OP_ERROR(dest, "fopen");
		pfs_fclose(src_fp);
		if (dest_bak) {
			if (pfs_rename(dest_bak, dest) < 0)
				FILE_OP_ERROR(dest_bak, "rename");
			s_free(dest_bak);
		}
		return -1;
	}

	if (change_file_mode_rw(dest_fp, dest) < 0) {
		FILE_OP_ERROR(dest, "chmod");
		s_warning(_("can't change file mode\n"));
	}

	while ((n_read = pfs_fread(buf, sizeof(gchar), sizeof(buf), src_fp)) > 0) {
		if (n_read < sizeof(buf) && pfs_ferror(src_fp))
			break;
		if (pfs_fwrite(buf, n_read, 1, dest_fp) < 1) {
			s_warning(_("writing to %s failed.\n"), dest);
			pfs_fclose(dest_fp);
			pfs_fclose(src_fp);
			pfs_unlink(dest);
			if (dest_bak) {
				if (pfs_rename(dest_bak, dest) < 0)
					FILE_OP_ERROR(dest_bak, "rename");
				s_free(dest_bak);
			}
			return -1;
		}
	}

	if (pfs_ferror(src_fp)) {
		FILE_OP_ERROR(src, "fread");
		err = TRUE;
	}
	pfs_fclose(src_fp);
	if (pfs_fclose(dest_fp) == EOF) {
		FILE_OP_ERROR(dest, "fclose");
		err = TRUE;
	}

	if (err) {
		pfs_unlink(dest);
		if (dest_bak) {
			if (pfs_rename(dest_bak, dest) < 0)
				FILE_OP_ERROR(dest_bak, "rename");
			s_free(dest_bak);
		}
		return -1;
	}

	if (keep_backup == FALSE && dest_bak)
		pfs_unlink(dest_bak);

	s_free(dest_bak);

	return 0;
}

gint move_file(const gchar *src, const gchar *dest, gboolean overwrite)
{
	if (overwrite == FALSE && is_file_exist(dest)) {
		s_warning("move_file(): file %s already exists.", dest);
		return -1;
	}

	if (pfs_rename(src, dest) == 0) return 0;

	if (EXDEV != errno) {
		FILE_OP_ERROR(src, "rename");
		return -1;
	}

	if (copy_file(src, dest, FALSE) < 0) return -1;

	pfs_unlink(src);

	return 0;
}

/* convert line endings into CRLF. If the last line doesn't end with
 * linebreak, add it.
 */
gchar *canonicalize_str(const gchar *str)
{
	const gchar *p;
	guint new_len = 0;
	gchar *out, *outp;

	for (p = str; *p != '\0'; ++p) {
		if (*p != '\r') {
			++new_len;
			if (*p == '\n')
				++new_len;
		}
	}
	if (p == str || *(p - 1) != '\n')
		new_len += 2;

	out = outp = s_malloc(new_len + 1);
	for (p = str; *p != '\0'; ++p) {
		if (*p != '\r') {
			if (*p == '\n')
				*outp++ = '\r';
			*outp++ = *p;
		}
	}
	if (p == str || *(p - 1) != '\n') {
		*outp++ = '\r';
		*outp++ = '\n';
	}
	*outp = '\0';

	return out;
}

gint canonicalize_file(const gchar *src, const gchar *dest)
{
	PFSFile *src_fp, *dest_fp;
	gchar buf[BUFFSIZE];
	gint len;
	gboolean err = FALSE;
	gboolean last_linebreak = FALSE;

	if ((src_fp = pfs_fopen(src, "rb")) == NULL) {
		FILE_OP_ERROR(src, "fopen");
		return -1;
	}

	if ((dest_fp = pfs_fopen(dest, "wb")) == NULL) {
		FILE_OP_ERROR(dest, "fopen");
		pfs_fclose(src_fp);
		return -1;
	}

	if (change_file_mode_rw(dest_fp, dest) < 0) {
		FILE_OP_ERROR(dest, "chmod");
		s_warning("can't change file mode\n");
	}

	while (pfs_fgets(buf, sizeof(buf), src_fp) != NULL) {
		gint r = 0;

		len = strlen(buf);
		if (len == 0) break;
		last_linebreak = FALSE;

		if (buf[len - 1] != '\n') {
			last_linebreak = TRUE;
			r = pfs_fputs(buf, dest_fp);
		} else if (len > 1 && buf[len - 1] == '\n' && buf[len - 2] == '\r') {
			r = pfs_fputs(buf, dest_fp);
		} else {
			if (len > 1) {
				r = pfs_fwrite(buf, len - 1, 1, dest_fp);
				if (r != 1)
					r = EOF;
			}
			if (r != EOF)
				r = pfs_fputs("\r\n", dest_fp);
		}

		if (r == EOF) {
			s_warning("writing to %s failed.\n", dest);
			pfs_fclose(dest_fp);
			pfs_fclose(src_fp);
			pfs_unlink(dest);
			return -1;
		}
	}

	if (last_linebreak == TRUE) {
		if (pfs_fputs("\r\n", dest_fp) == EOF)
			err = TRUE;
	}

	if (pfs_ferror(src_fp)) {
		FILE_OP_ERROR(src, "fread");
		err = TRUE;
	}
	pfs_fclose(src_fp);
	if (pfs_fclose(dest_fp) == EOF) {
		FILE_OP_ERROR(dest, "fclose");
		err = TRUE;
	}

	if (err) {
		pfs_unlink(dest);
		return -1;
	}

	return 0;
}

gint canonicalize_file_replace(const gchar *file)
{
	gchar *tmp_file;

	tmp_file = get_tmp_file();

	if (canonicalize_file(file, tmp_file) < 0) {
		s_free(tmp_file);
		return -1;
	}

	if (move_file(tmp_file, file, TRUE) < 0) {
		s_warning("can't replace %s .\n", file);
		pfs_unlink(tmp_file);
		s_free(tmp_file);
		return -1;
	}

	s_free(tmp_file);
	return 0;
}

gint change_file_mode_rw(PFSFile *fp, const gchar *file)
{
	return 0;
}

PFSFile *my_tmpfile(void)
{
	gchar *tmp_file;
	PFSFile *fp;

	tmp_file = get_tmp_file();
	fp = pfs_fopen_tmpfile(tmp_file, "w+b");
	s_free(tmp_file);

	return fp;
}









































































PFSFile *str_open_as_stream(const gchar *str)
{
	PFSFile *fp;
	size_t len;

	g_return_val_if_fail(str != NULL, NULL);

	fp = my_tmpfile();
	if (!fp) {
		FILE_OP_ERROR("str_open_as_stream", "my_tmpfile");
		return NULL;
	}

	len = strlen(str);
	if (len == 0) return fp;

	if (pfs_fwrite(str, len, 1, fp) != 1) {
		FILE_OP_ERROR("str_open_as_stream", "fwrite");
		pfs_fclose(fp);
		return NULL;
	}

	pfs_rewind(fp);
	return fp;
}

gint str_write_to_file(const gchar *str, const gchar *file)
{
	PFSFile *fp;
	size_t len;

	g_return_val_if_fail(str != NULL, -1);
	g_return_val_if_fail(file != NULL, -1);

	if ((fp = pfs_fopen(file, "wb")) == NULL) {
		FILE_OP_ERROR(file, "fopen");
		return -1;
	}

	len = strlen(str);
	if (len == 0) {
		pfs_fclose(fp);
		return 0;
	}

	if (pfs_fwrite(str, len, 1, fp) != 1) {
		FILE_OP_ERROR(file, "fwrite");
		pfs_fclose(fp);
		pfs_unlink(file);
		return -1;
	}

	if (pfs_fclose(fp) == EOF) {
		FILE_OP_ERROR(file, "fclose");
		pfs_unlink(file);
		return -1;
	}

	return 0;
}

gint execute_async(gchar *const argv[])
{
	pid_t pid;

	if ((pid = fork()) < 0) {
		perror("fork");
		return -1;
	}

	if (pid == 0) {			/* child process */
		pid_t gch_pid;

		if ((gch_pid = fork()) < 0) {
			perror("fork");
			_exit(1);
		}

		if (gch_pid == 0) {	/* grandchild process */
			execvp(argv[0], argv);

			perror("execvp");
			_exit(1);
		}

		_exit(0);
	}

	waitpid(pid, NULL, 0);

	return 0;
}

gint execute_sync(gchar *const argv[])
{
	pid_t pid;

	if ((pid = fork()) < 0) {
		perror("fork");
		return -1;
	}

	if (pid == 0) {		/* child process */
		execvp(argv[0], argv);

		perror("execvp");
		_exit(1);
	}

	waitpid(pid, NULL, 0);

	return 0;
}

gint execute_command_line(const gchar *cmdline, gboolean async)
{
	gchar **argv;
	gint ret;

	argv = strsplit_with_quote(cmdline, " ", 0);

	if (async)
		ret = execute_async(argv);
	else
		ret = execute_sync(argv);
	s_strfreev(argv);

	return ret;
}

static gchar *default_browser_cmd = "netscape -remote openURL(%s,raise)";










































gint open_uri(const gchar *uri, const gchar *cmdline)
{
	gchar buf[BUFFSIZE];
	gchar *p;

	g_return_val_if_fail(uri != NULL, -1);

	if (cmdline &&
	    (p = strchr(cmdline, '%')) && *(p + 1) == 's' &&
	    !strchr(p + 2, '%'))
		snprintf(buf, sizeof(buf), cmdline, uri);
	else {
		if (cmdline)
			s_warning(_("Open URI command line is invalid: `%s'"),
				  cmdline);
		snprintf(buf, sizeof(buf), default_browser_cmd, uri);
	}

	execute_command_line(buf, TRUE);

	return 0;
}

/* The time zone in minutes from UTC; -1 is the one of the system */
static gint timezone_offset = -1;

void scemail_set_timezone(gint offset)
{
	timezone_offset = offset;
}
/* Returns the time, moved by the time zone if one is set. */
time_t get_current_time(void)
{
	time_t t;

	t = time(NULL);
	if (timezone_offset != -1)
		t += tzoffset_sec(&t);

	return t;
}

time_t remote_tzoffset_sec(const gchar *zone)
{
	static gchar ustzstr[] = "PSTPDTMSTMDTCSTCDTESTEDT";
	gchar zone3[4];
	gchar *p;
	gchar c;
	gint iustz;
	gint offset;
	time_t remoteoffset;

	strncpy(zone3, zone, 3);
	zone3[3] = '\0';
	remoteoffset = 0;

	if (sscanf(zone, "%c%d", &c, &offset) == 2 &&
	    (c == '+' || c == '-')) {
		remoteoffset = ((offset / 100) * 60 + (offset % 100)) * 60;
		if (c == '-')
			remoteoffset = -remoteoffset;
	} else if (!strncmp(zone, "UT" , 2) ||
		   !strncmp(zone, "GMT", 2)) {
		remoteoffset = 0;
	} else if (strlen(zone3) == 3 &&
		   (p = strstr(ustzstr, zone3)) != NULL &&
		   (p - ustzstr) % 3 == 0) {
		iustz = ((gint)(p - ustzstr) / 3 + 1) / 2 - 8;
		remoteoffset = iustz * 3600;
	} else if (strlen(zone3) == 1) {
		switch (zone[0]) {
		case 'Z': remoteoffset =   0; break;
		case 'A': remoteoffset =  -1; break;
		case 'B': remoteoffset =  -2; break;
		case 'C': remoteoffset =  -3; break;
		case 'D': remoteoffset =  -4; break;
		case 'E': remoteoffset =  -5; break;
		case 'F': remoteoffset =  -6; break;
		case 'G': remoteoffset =  -7; break;
		case 'H': remoteoffset =  -8; break;
		case 'I': remoteoffset =  -9; break;
		case 'K': remoteoffset = -10; break; /* J is not used */
		case 'L': remoteoffset = -11; break;
		case 'M': remoteoffset = -12; break;
		case 'N': remoteoffset =   1; break;
		case 'O': remoteoffset =   2; break;
		case 'P': remoteoffset =   3; break;
		case 'Q': remoteoffset =   4; break;
		case 'R': remoteoffset =   5; break;
		case 'S': remoteoffset =   6; break;
		case 'T': remoteoffset =   7; break;
		case 'U': remoteoffset =   8; break;
		case 'V': remoteoffset =   9; break;
		case 'W': remoteoffset =  10; break;
		case 'X': remoteoffset =  11; break;
		case 'Y': remoteoffset =  12; break;
		default:  remoteoffset =   0; break;
		}
		remoteoffset = remoteoffset * 3600;
	}

	return remoteoffset;
}

time_t tzoffset_sec(time_t *now)
{
	struct tm gmt, *lt;
	gint off;

	if (timezone_offset != -1)
		off = timezone_offset;
	else {
		gmt = *gmtime(now);
		lt = localtime(now);

		off = (lt->tm_hour - gmt.tm_hour) * 60 + lt->tm_min - gmt.tm_min;

		if (lt->tm_year < gmt.tm_year)
			off -= 24 * 60;
		else if (lt->tm_year > gmt.tm_year)
			off += 24 * 60;
		else if (lt->tm_yday < gmt.tm_yday)
			off -= 24 * 60;
		else if (lt->tm_yday > gmt.tm_yday)
			off += 24 * 60;
	}

	if (off >= 24 * 60)		/* should be impossible */
		off = 23 * 60 + 59;	/* if not, insert silly value */
	if (off <= -24 * 60)
		off = -(23 * 60 + 59);

	return off * 60;
}

/* calculate timezone offset */
gchar *tzoffset(time_t *now)
{
	static gchar offset_string[6];
	struct tm gmt, *lt;
	gint off;
	gchar sign = '+';

	if (timezone_offset != -1)
		off = timezone_offset;
	else {
		gmt = *gmtime(now);
		lt = localtime(now);

		off = (lt->tm_hour - gmt.tm_hour) * 60 + lt->tm_min - gmt.tm_min;

		if (lt->tm_year < gmt.tm_year)
			off -= 24 * 60;
		else if (lt->tm_year > gmt.tm_year)
			off += 24 * 60;
		else if (lt->tm_yday < gmt.tm_yday)
			off -= 24 * 60;
		else if (lt->tm_yday > gmt.tm_yday)
			off += 24 * 60;
	}

	if (off < 0) {
		sign = '-';
		off = -off;
	}

	if (off >= 24 * 60)		/* should be impossible */
		off = 23 * 60 + 59;	/* if not, insert silly value */

	sprintf(offset_string, "%c%02d%02d", sign, off / 60, off % 60);

	return offset_string;
}

void get_rfc822_date(gchar *buf, gint len)
{
	struct tm *lt;
	time_t t;
	gchar day[4], mon[4];
	gint dd, hh, mm, ss, yyyy;

	t = get_current_time();
	lt = localtime(&t);

	sscanf(asctime(lt), "%3s %3s %d %d:%d:%d %d\n",
	       day, mon, &dd, &hh, &mm, &ss, &yyyy);
	snprintf(buf, len, "%s, %d %s %d %02d:%02d:%02d %s",
		   day, dd, mon, yyyy, hh, mm, ss, tzoffset(&t));
}

static PFSFile *log_fp = NULL;

void set_log_file(const gchar *filename)
{
	if (log_fp) return;
	log_fp = pfs_fopen(filename, "wb");
	if (!log_fp)
		FILE_OP_ERROR(filename, "fopen");
}

void close_log_file(void)
{
	if (log_fp) {
		pfs_fclose(log_fp);
		log_fp = NULL;
	}
}

static guint log_verbosity_count = 0;

void log_verbosity_set(gboolean verbose)
{
	if (verbose)
		log_verbosity_count++;
	else if (log_verbosity_count > 0)
		log_verbosity_count--;
}

void debug_print(const gchar *format, ...)
{
	va_list args;
	gchar buf[BUFFSIZE];

	if (!debug_mode) return;

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	fputs(buf, stdout);
}

#define TIME_LEN	11

void log_print(const gchar *format, ...)
{
	va_list args;
	gchar buf[BUFFSIZE + TIME_LEN];
	time_t t;

	t = get_current_time();
	strftime(buf, TIME_LEN + 1, "[%H:%M:%S] ", localtime(&t));

	va_start(args, format);
	vsnprintf(buf + TIME_LEN, BUFFSIZE, format, args);
	va_end(args);

	if (debug_mode) fputs(buf, stdout);
	if (log_fp) {
		pfs_fputs(buf, log_fp);
		pfs_fflush(log_fp);
	}
}

void log_message(const gchar *format, ...)
{
	va_list args;
	gchar buf[BUFFSIZE + TIME_LEN];
	time_t t;

	t = get_current_time();
	strftime(buf, TIME_LEN + 1, "[%H:%M:%S] ", localtime(&t));

	va_start(args, format);
	vsnprintf(buf + TIME_LEN, BUFFSIZE, format, args);
	va_end(args);

	if (debug_mode) s_message("%s", buf + TIME_LEN);
	if (log_fp) {
		pfs_fwrite(buf, TIME_LEN, 1, log_fp);
		pfs_fputs("* message: ", log_fp);
		pfs_fputs(buf + TIME_LEN, log_fp);
		pfs_fflush(log_fp);
	}
}

void log_warning(const gchar *format, ...)
{
	va_list args;
	gchar buf[BUFFSIZE + TIME_LEN];
	time_t t;

	t = get_current_time();
	strftime(buf, TIME_LEN + 1, "[%H:%M:%S] ", localtime(&t));

	va_start(args, format);
	vsnprintf(buf + TIME_LEN, BUFFSIZE, format, args);
	va_end(args);

	s_warning("%s", buf);
	if (log_fp) {
		pfs_fwrite(buf, TIME_LEN, 1, log_fp);
		pfs_fputs("** warning: ", log_fp);
		pfs_fputs(buf + TIME_LEN, log_fp);
		pfs_fflush(log_fp);
	}
}

void log_error(const gchar *format, ...)
{
	va_list args;
	gchar buf[BUFFSIZE + TIME_LEN];
	time_t t;

	t = get_current_time();
	strftime(buf, TIME_LEN + 1, "[%H:%M:%S] ", localtime(&t));

	va_start(args, format);
	vsnprintf(buf + TIME_LEN, BUFFSIZE, format, args);
	va_end(args);

	s_warning("%s", buf);
	if (log_fp) {
		pfs_fwrite(buf, TIME_LEN, 1, log_fp);
		pfs_fputs("*** error: ", log_fp);
		pfs_fputs(buf + TIME_LEN, log_fp);
		pfs_fflush(log_fp);
	}
}
