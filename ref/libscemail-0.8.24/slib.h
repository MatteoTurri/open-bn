/*
 * A small replacement of GLib. The types and the macros have the names of
 * GLib 1.2, the functions the prefix s_ instead of g_.
 */

#ifndef __SLIB_H__
#define __SLIB_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NULL
#  define NULL	((void *)0)
#endif

#ifndef FALSE
#  define FALSE	(0)
#endif

#ifndef TRUE
#  define TRUE	(!FALSE)
#endif

#undef MAX
#define MAX(a, b)	(((a) > (b)) ? (a) : (b))

#undef MIN
#define MIN(a, b)	(((a) > (b)) ? (b) : (a))

#undef ABS
#define ABS(a)		(((a) < 0) ? -(a) : (a))

typedef char		gchar;
typedef short		gshort;
typedef long		glong;
typedef int		gint;
typedef gint		gboolean;

typedef unsigned char	guchar;
typedef unsigned short	gushort;
typedef unsigned long	gulong;
typedef unsigned int	guint;

typedef float		gfloat;
typedef double		gdouble;

typedef signed char	gint8;
typedef unsigned char	guint8;
typedef signed short	gint16;
typedef unsigned short	guint16;
typedef signed int	gint32;
typedef unsigned int	guint32;

typedef void		*gpointer;
typedef const void	*gconstpointer;

#define G_MAXINT	INT_MAX
#define G_MININT	INT_MIN

#define G_DIR_SEPARATOR		'/'
#define G_DIR_SEPARATOR_S	"/"

#define GPOINTER_TO_INT(p)	((gint)(p))
#define GPOINTER_TO_UINT(p)	((guint)(p))
#define GINT_TO_POINTER(i)	((gpointer)(i))
#define GUINT_TO_POINTER(u)	((gpointer)(u))

#define G_GNUC_PRINTF(format_idx, arg_idx) \
	__attribute__((format (printf, format_idx, arg_idx)))

#define g_return_if_fail(expr) \
{ \
	if (!(expr)) { \
		s_warning("file %s: line %d: assertion `%s' failed.\n", \
			  __FILE__, __LINE__, #expr); \
		return; \
	} \
}

#define g_return_val_if_fail(expr, val) \
{ \
	if (!(expr)) { \
		s_warning("file %s: line %d: assertion `%s' failed.\n", \
			  __FILE__, __LINE__, #expr); \
		return val; \
	} \
}

typedef struct _GList		GList;
typedef struct _GSList		GSList;
typedef struct _GNode		GNode;
typedef struct _GString		GString;
typedef struct _GPtrArray	GPtrArray;
typedef struct _GHashNode	GHashNode;
typedef struct _GHashTable	GHashTable;

struct _GList
{
	gpointer data;
	GList *next;
	GList *prev;
};

struct _GSList
{
	gpointer data;
	GSList *next;
};

struct _GNode
{
	gpointer data;
	GNode *next;
	GNode *prev;
	GNode *parent;
	GNode *children;
};

struct _GString
{
	gchar *str;
	gint len;
	guint alloc;
};

struct _GPtrArray
{
	gpointer *pdata;
	gint len;
	guint alloc;
};

typedef gint     (*GCompareFunc)	(gconstpointer	 a,
					 gconstpointer	 b);
typedef void     (*GFunc)		(gpointer	 data,
					 gpointer	 user_data);
typedef guint    (*GHashFunc)		(gconstpointer	 key);
typedef void     (*GHFunc)		(gpointer	 key,
					 gpointer	 value,
					 gpointer	 user_data);
typedef gboolean (*GNodeTraverseFunc)	(GNode		*node,
					 gpointer	 data);

struct _GHashNode
{
	gpointer key;
	gpointer value;
	GHashNode *next;
};

struct _GHashTable
{
	guint size;
	GHashNode **nodes;
	GHashFunc hash_func;
	GCompareFunc key_equal_func;
};

typedef enum
{
	G_IN_ORDER,
	G_PRE_ORDER,
	G_POST_ORDER,
	G_LEVEL_ORDER
} GTraverseType;

typedef enum
{
	G_TRAVERSE_LEAFS	= 1 << 0,
	G_TRAVERSE_NON_LEAFS	= 1 << 1,
	G_TRAVERSE_ALL		= G_TRAVERSE_LEAFS | G_TRAVERSE_NON_LEAFS
} GTraverseFlags;

#define g_slist_next(slist)	((slist) ? (((GSList *)(slist))->next) : NULL)
#define g_list_previous(list)	((list) ? (((GList *)(list))->prev) : NULL)
#define g_list_next(list)	((list) ? (((GList *)(list))->next) : NULL)

#define g_ptr_array_index(array, index)	((array)->pdata)[index]

#define G_NODE_IS_ROOT(node)	(((GNode *)(node))->parent == NULL && \
				 ((GNode *)(node))->prev == NULL && \
				 ((GNode *)(node))->next == NULL)
#define G_NODE_IS_LEAF(node)	(((GNode *)(node))->children == NULL)

#define g_node_append(parent, node) \
	s_node_insert_before((parent), NULL, (node))
#define g_node_append_data(parent, data) \
	s_node_insert_before((parent), NULL, s_node_new(data))

#define g_new(type, count) \
	((type *)s_malloc((unsigned)sizeof(type) * (count)))
#define g_new0(type, count) \
	((type *)s_malloc0((unsigned)sizeof(type) * (count)))

/* pointer arrays */
GPtrArray *s_ptr_array_new	(void);
void	   s_ptr_array_free	(GPtrArray	*array,
				 gboolean	 free_segment);
void	   s_ptr_array_add	(GPtrArray	*array,
				 gpointer	 data);

/* hash tables */
guint s_str_hash		(gconstpointer	 key);
gint  s_str_equal		(gconstpointer	 a,
				 gconstpointer	 b);
guint s_int_hash		(gconstpointer	 key);
gint  s_int_equal		(gconstpointer	 a,
				 gconstpointer	 b);
guint s_direct_hash		(gconstpointer	 key);
gint  s_direct_equal		(gconstpointer	 a,
				 gconstpointer	 b);

GHashTable *s_hash_table_new_with_table_size	(GHashFunc	 hash_func,
						 GCompareFunc	 key_equal_func,
						 guint		 size);
GHashTable *s_hash_table_new	(GHashFunc	 hash_func,
				 GCompareFunc	 key_equal_func);
void	    s_hash_table_destroy(GHashTable	*table);
void	    s_hash_table_insert	(GHashTable	*table,
				 gpointer	 key,
				 gpointer	 value);
gpointer    s_hash_table_lookup	(GHashTable	*table,
				 gconstpointer	 key);
void	    s_hash_table_foreach(GHashTable	*table,
				 GHFunc		 func,
				 gpointer	 user_data);

/* singly linked lists */
GSList *s_slist_append		(GSList		*list,
				 gpointer	 data);
GSList *s_slist_prepend		(GSList		*list,
				 gpointer	 data);
GSList *s_slist_remove		(GSList		*list,
				 gpointer	 data);
GSList *s_slist_insert		(GSList		*list,
				 gpointer	 data,
				 gint		 pos);
GSList *s_slist_concat		(GSList		*list1,
				 GSList		*list2);
gint    s_slist_length		(GSList		*list);
GSList *s_slist_last		(GSList		*list);
GSList *s_slist_nth		(GSList		*list,
				 gint		 n);
GSList *s_slist_find		(GSList		*list,
				 gpointer	 data);
GSList *s_slist_find_custom	(GSList		*list,
				 gpointer	 data,
				 GCompareFunc	 func);
GSList *s_slist_sort		(GSList		*list,
				 GCompareFunc	 func);
void    s_slist_free		(GSList		*list);

/* doubly linked lists */
GList *s_list_append		(GList		*list,
				 gpointer	 data);
GList *s_list_prepend		(GList		*list,
				 gpointer	 data);
GList *s_list_remove		(GList		*list,
				 gpointer	 data);
GList *s_list_insert		(GList		*list,
				 gpointer	 data,
				 gint		 pos);
GList *s_list_concat		(GList		*list1,
				 GList		*list2);
gint   s_list_length		(GList		*list);
GList *s_list_first		(GList		*list);
GList *s_list_last		(GList		*list);
GList *s_list_nth		(GList		*list,
				 gint		 n);
GList *s_list_find		(GList		*list,
				 gpointer	 data);
GList *s_list_find_custom	(GList		*list,
				 gpointer	 data,
				 GCompareFunc	 func);
GList *s_list_sort		(GList		*list,
				 GCompareFunc	 func);
void   s_list_free		(GList		*list);

/* memory */
gpointer s_malloc		(gulong		 size);
gpointer s_malloc0		(gulong		 size);
gpointer s_realloc		(gpointer	 mem,
				 gulong		 size);
void	 s_free			(gpointer	 mem);

/* strings */
gchar *s_strdup			(const gchar	*str);
gchar *s_strndup		(const gchar	*str,
				 guint		 n);
gchar *s_strchug		(gchar		*str);
gchar *s_strchomp		(gchar		*str);
void   s_strdown		(gchar		*str);
gint   s_strcasecmp		(const gchar	*s1,
				 const gchar	*s2);
gint   s_strncasecmp		(const gchar	*s1,
				 const gchar	*s2,
				 guint		 n);

#define g_strstrip(string)	s_strchomp(s_strchug(string))

/* Messages on the standard output; s_error() ends the program */
void s_message			(const gchar	*format, ...)
				 G_GNUC_PRINTF(1, 2);
void s_warning			(const gchar	*format, ...)
				 G_GNUC_PRINTF(1, 2);
void s_error			(const gchar	*format, ...)
				 G_GNUC_PRINTF(1, 2);

gchar *s_get_current_dir	(void);
gchar *s_get_home_dir		(void);
gchar *s_get_prgname		(void);
void   s_set_prgname		(const gchar	*prgname);

gchar *s_basename		(const gchar	*file_name);
gchar *s_dirname		(const gchar	*file_name);

gchar **s_strsplit		(const gchar	*string,
				 const gchar	*delimiter,
				 gint		 max_tokens);
void	s_strfreev		(gchar		**str_array);
gchar  *s_strconcat		(const gchar	*string1, ...);
gchar  *s_strdup_printf		(const gchar	*format, ...)
				 G_GNUC_PRINTF(1, 2);

void s_qsort			(gpointer	 base,
				 gint		 nmemb,
				 gint		 size,
				 GCompareFunc	 func);

/* n-ary trees */
GNode *s_node_new		(gpointer	 data);
void   s_node_destroy		(GNode		*node);
void   s_node_unlink		(GNode		*node);
GNode *s_node_insert_before	(GNode		*parent,
				 GNode		*sibling,
				 GNode		*node);
guint  s_node_depth		(GNode		*node);
void   s_node_traverse		(GNode		*root,
				 GTraverseType	 order,
				 GTraverseFlags	 flags,
				 gint		 max_depth,
				 GNodeTraverseFunc func,
				 gpointer	 data);
GNode *s_node_find		(GNode		*root,
				 GTraverseType	 order,
				 GTraverseFlags	 flags,
				 gpointer	 data);

/* growing strings */
GString *s_string_new		(const gchar	*init);
void	 s_string_free		(GString	*string,
				 gboolean	 free_segment);
GString *s_string_assign	(GString	*string,
				 const gchar	*rval);
GString *s_string_truncate	(GString	*string,
				 gint		 len);
GString *s_string_append	(GString	*string,
				 const gchar	*val);
GString *s_string_append_c	(GString	*string,
				 gchar		 c);
GString *s_string_erase		(GString	*string,
				 gint		 pos,
				 gint		 len);

#ifdef __cplusplus
}
#endif

#endif /* __SLIB_H__ */
