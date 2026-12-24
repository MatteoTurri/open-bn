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
#line 1 "procmsg.c"
#include "defs.h"

#include "slib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "intl.h"
#include "utils.h"
#include "procmsg.h"
#include "procheader.h"
#include "send.h"
#include "procmime.h"
#include "folder.h"
#if USE_GPGME
#endif

typedef struct _FlagInfo	FlagInfo;

struct _FlagInfo
{
	guint    msgnum;
	MsgFlags flags;
};

static void mark_sum_func			(gpointer	 key,
						 gpointer	 value,
						 gpointer	 data);

static GHashTable *procmsg_read_mark_file	(FolderItem	*item);

static gint procmsg_cmp_by_mark			(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_unread		(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_mime			(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_label		(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_number		(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_size			(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_date			(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_from			(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_subject		(gconstpointer	 a,
						 gconstpointer	 b);
static gint procmsg_cmp_by_to			(gconstpointer	 a,
						 gconstpointer	 b);


GHashTable *procmsg_msg_hash_table_create(GSList *mlist)
{
	GHashTable *msg_table;

	if (mlist == NULL) return NULL;

	msg_table = s_hash_table_new(NULL, s_direct_equal);
	procmsg_msg_hash_table_append(msg_table, mlist);

	return msg_table;
}

void procmsg_msg_hash_table_append(GHashTable *msg_table, GSList *mlist)
{
	GSList *cur;
	MsgInfo *msginfo;

	if (msg_table == NULL || mlist == NULL) return;

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;

		s_hash_table_insert(msg_table,
				    GUINT_TO_POINTER(msginfo->msgnum),
				    msginfo);
	}
}

GHashTable *procmsg_to_folder_hash_table_create(GSList *mlist)
{
	GHashTable *msg_table;
	GSList *cur;
	MsgInfo *msginfo;

	if (mlist == NULL) return NULL;

	msg_table = s_hash_table_new(NULL, s_direct_equal);

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		s_hash_table_insert(msg_table, msginfo->to_folder, msginfo);
	}

	return msg_table;
}

static gint procmsg_read_cache_data_str(PFSFile *fp, gchar **str)
{
	gchar buf[BUFFSIZE];
	gint ret = 0;
	size_t len;

	if (pfs_fread(&len, sizeof(len), 1, fp) == 1) {
		if (len < 0)
			ret = -1;
		else {
			gchar *tmp = NULL;

			while (len > 0) {
				size_t size = MIN(len, BUFFSIZE - 1);

				if (pfs_fread(buf, size, 1, fp) != 1) {
					ret = -1;
					if (tmp) s_free(tmp);
					*str = NULL;
					break;
				}

				buf[size] = '\0';
				if (tmp) {
					*str = s_strconcat(tmp, buf, NULL);
					s_free(tmp);
					tmp = *str;
				} else
					tmp = *str = s_strdup(buf);

				len -= size;
			}
		}
	} else
		ret = -1;

	if (ret < 0)
		s_warning(_("Cache data is corrupted\n"));

	return ret;
}

#define READ_CACHE_DATA(data, fp) \
{ \
	if (procmsg_read_cache_data_str(fp, &data) < 0) { \
		procmsg_msginfo_free(msginfo); \
		break; \
	} \
}

#define READ_CACHE_DATA_INT(n, fp) \
{ \
	if (pfs_fread(&n, sizeof(n), 1, fp) != 1) { \
		s_warning(_("Cache data is corrupted\n")); \
		procmsg_msginfo_free(msginfo); \
		break; \
	} \
}







GSList *procmsg_read_cache(FolderItem *item, gboolean scan_file)
{
	GSList *mlist = NULL;
	GSList *last = NULL;
	gchar *cache_file;
	PFSFile *fp;
	MsgInfo *msginfo;
	MsgFlags default_flags;
	gint ver;
	guint num;
	FolderType type;

	g_return_val_if_fail(item != NULL, NULL);
	g_return_val_if_fail(item->folder != NULL, NULL);
	type = item->folder->type;

	default_flags.perm_flags = MSG_NEW|MSG_UNREAD;
	default_flags.tmp_flags = MSG_CACHED;
	if (type == F_MH || type == F_IMAP) {
		if (item->stype == F_QUEUE) {
			MSG_SET_TMP_FLAGS(default_flags, MSG_QUEUED);
		} else if (item->stype == F_DRAFT) {
			MSG_SET_TMP_FLAGS(default_flags, MSG_DRAFT);
		}
	}
	if (type == F_IMAP) {
		MSG_SET_TMP_FLAGS(default_flags, MSG_IMAP);
	}

	if (type == F_MH) {
		gchar *path;

		path = folder_item_get_path(item);
		if (change_dir(path) < 0) {
			s_free(path);
			return NULL;
		}
		s_free(path);
	}
	cache_file = folder_item_get_cache_file(item);
	if ((fp = pfs_fopen(cache_file, "rb")) == NULL) {
		debug_print(_("No cache file\n"));
		s_free(cache_file);
		return NULL;
	}
	s_free(cache_file);

	debug_print(_("Reading summary cache...\n"));

	/* compare cache version */
	if (pfs_fread(&ver, sizeof(ver), 1, fp) != 1 ||
	    CACHE_VERSION != ver) {
		debug_print(_("Cache version is different. Discarding it.\n"));
		pfs_fclose(fp);
		return NULL;
	}

	while (pfs_fread(&num, sizeof(num), 1, fp) == 1) {
		msginfo = g_new0(MsgInfo, 1);
		msginfo->msgnum = num;
		READ_CACHE_DATA_INT(msginfo->size, fp);
		READ_CACHE_DATA_INT(msginfo->mtime, fp);
		READ_CACHE_DATA_INT(msginfo->date_t, fp);
		READ_CACHE_DATA_INT(msginfo->flags.tmp_flags, fp);

		READ_CACHE_DATA(msginfo->fromname, fp);

		READ_CACHE_DATA(msginfo->date, fp);
		READ_CACHE_DATA(msginfo->from, fp);
		READ_CACHE_DATA(msginfo->to, fp);
		READ_CACHE_DATA(msginfo->newsgroups, fp);
		READ_CACHE_DATA(msginfo->subject, fp);
		READ_CACHE_DATA(msginfo->msgid, fp);
		READ_CACHE_DATA(msginfo->inreplyto, fp);

		MSG_SET_PERM_FLAGS(msginfo->flags, default_flags.perm_flags);
		MSG_SET_TMP_FLAGS(msginfo->flags, default_flags.tmp_flags);

		/* if the message file doesn't exist or is changed,
		   don't add the data */
		if (type == F_MH && scan_file &&
		    folder_item_is_msg_changed(item, msginfo))
			procmsg_msginfo_free(msginfo);
		else {
			msginfo->folder = item;

			if (!mlist)
				last = mlist = s_slist_append(NULL, msginfo);
			else {
				last = s_slist_append(last, msginfo);
				last = last->next;
			}
		}
	}

	pfs_fclose(fp);
	debug_print(_("done.\n"));

	return mlist;
}

#undef READ_CACHE_DATA
#undef READ_CACHE_DATA_INT


void procmsg_set_flags(GSList *mlist, FolderItem *item)
{
	GSList *cur, *tmp;
	gint newmsg = 0;
	gint lastnum = 0;
	MsgInfo *msginfo;
	GHashTable *mark_table;
	MsgFlags *flags;

	if (!mlist) return;
	g_return_if_fail(item != NULL);
	g_return_if_fail(item->folder != NULL);

	debug_print(_("Marking the messages...\n"));

	mark_table = procmsg_read_mark_file(item);

	if (!mark_table) return;

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;

		if (lastnum < msginfo->msgnum)
			lastnum = msginfo->msgnum;

		flags = s_hash_table_lookup
			(mark_table, GUINT_TO_POINTER(msginfo->msgnum));

		if (flags != NULL) {
			/* add the permanent flags only */
			msginfo->flags.perm_flags = flags->perm_flags;
			if (item->folder->type == F_IMAP) {
				MSG_SET_TMP_FLAGS(msginfo->flags, MSG_IMAP);
			}
		} else {
			/* not found (new message) */
			if (newmsg == 0) {
				for (tmp = mlist; tmp != cur; tmp = tmp->next)
					MSG_UNSET_PERM_FLAGS
						(((MsgInfo *)tmp->data)->flags,
						 MSG_NEW);
			}
			newmsg++;
		}
	}

	item->last_num = lastnum;

	debug_print(_("done.\n"));
	if (newmsg)
		debug_print(_("%d new message(s)\n"), newmsg);

	hash_free_value_mem(mark_table);
	s_hash_table_destroy(mark_table);
}

static FolderSortType cmp_func_sort_type;

GSList *procmsg_sort_msg_list(GSList *mlist, FolderSortKey sort_key,
			      FolderSortType sort_type)
{
	GCompareFunc cmp_func;

	switch (sort_key) {
	case SORT_BY_MARK:
		cmp_func = procmsg_cmp_by_mark; break;
	case SORT_BY_UNREAD:
		cmp_func = procmsg_cmp_by_unread; break;
	case SORT_BY_MIME:
		cmp_func = procmsg_cmp_by_mime; break;
	case SORT_BY_LABEL:
		cmp_func = procmsg_cmp_by_label; break;
	case SORT_BY_NUMBER:
		cmp_func = procmsg_cmp_by_number; break;
	case SORT_BY_SIZE:
		cmp_func = procmsg_cmp_by_size; break;
	case SORT_BY_DATE:
		cmp_func = procmsg_cmp_by_date; break;
	case SORT_BY_FROM:
		cmp_func = procmsg_cmp_by_from; break;
	case SORT_BY_SUBJECT:
		cmp_func = procmsg_cmp_by_subject; break;
	case SORT_BY_TO:
		cmp_func = procmsg_cmp_by_to; break;
	default:
		return mlist;
	}

	cmp_func_sort_type = sort_type;

	mlist = s_slist_sort(mlist, cmp_func);

	return mlist;
}

gint procmsg_get_last_num_in_msg_list(GSList *mlist)
{
	GSList *cur;
	MsgInfo *msginfo;
	gint last = 0;

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		if (msginfo && msginfo->msgnum > last)
			last = msginfo->msgnum;
	}

	return last;
}

void procmsg_msg_list_free(GSList *mlist)
{
	GSList *cur;
	MsgInfo *msginfo;

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		procmsg_msginfo_free(msginfo);
	}
	s_slist_free(mlist);
}

void procmsg_write_cache(MsgInfo *msginfo, PFSFile *fp)
{
	MsgTmpFlags flags = msginfo->flags.tmp_flags & MSG_CACHED_FLAG_MASK;

	WRITE_CACHE_DATA_INT(msginfo->msgnum, fp);
	WRITE_CACHE_DATA_INT(msginfo->size, fp);
	WRITE_CACHE_DATA_INT(msginfo->mtime, fp);
	WRITE_CACHE_DATA_INT(msginfo->date_t, fp);
	WRITE_CACHE_DATA_INT(flags, fp);

	WRITE_CACHE_DATA(msginfo->fromname, fp);

	WRITE_CACHE_DATA(msginfo->date, fp);
	WRITE_CACHE_DATA(msginfo->from, fp);
	WRITE_CACHE_DATA(msginfo->to, fp);
	WRITE_CACHE_DATA(msginfo->newsgroups, fp);
	WRITE_CACHE_DATA(msginfo->subject, fp);
	WRITE_CACHE_DATA(msginfo->msgid, fp);
	WRITE_CACHE_DATA(msginfo->inreplyto, fp);
}

void procmsg_write_flags(MsgInfo *msginfo, PFSFile *fp)
{
	MsgPermFlags flags = msginfo->flags.perm_flags;

	WRITE_CACHE_DATA_INT(msginfo->msgnum, fp);
	WRITE_CACHE_DATA_INT(flags, fp);
}

typedef struct {
	gchar *data;
	guint  len;
	guint  size, step; /* the array grows by step bytes at a time */
} CacheArray;

static gint procmsg_cache_array_append(CacheArray *array, gconstpointer data,
				       guint len)
{
	gchar *new_data;

	g_return_val_if_fail(array != NULL, -1);
	g_return_val_if_fail(data != NULL, -1);
	g_return_val_if_fail(len > 0, -1);

	while (array->size < array->len + len) {
		new_data = s_realloc(array->data, array->size + array->step);
		if (!new_data)
			return -1;
		array->data = new_data;
		array->size += array->step;
	}

	memcpy(array->data + array->len, data, len);
	array->len += len;

	return 0;
}

#define APPEND_CACHE_DATA_INT(n, array) \
	procmsg_cache_array_append(array, &n, sizeof(n))

#define APPEND_CACHE_DATA(data, array) \
{ \
	gint len; \
 \
	if (data == NULL) { \
		len = 0; \
		APPEND_CACHE_DATA_INT(len, array); \
	} else { \
		len = strlen(data); \
		APPEND_CACHE_DATA_INT(len, array); \
		if (len > 0) \
			procmsg_cache_array_append(array, data, len); \
	} \
}

#define CACHE_ARRAY_SIZE	(128 * 1024)

/* Builds the file in memory and writes it at once. */
gint procmsg_write_cache_list(FolderItem *item, GSList *mlist)
{
	GSList *cur;
	MsgInfo *msginfo;
	gchar *cache_file;
	PFSFile *fp;
	CacheArray array;
	gint ver;
	MsgTmpFlags flags;

	if (item == NULL)
		errno = EINVAL;
	g_return_val_if_fail(item != NULL, -1);

	array.data = s_malloc(CACHE_ARRAY_SIZE);
	array.len = 0;
	array.size = array.step = CACHE_ARRAY_SIZE;
	if (!array.data) {
		errno = ENOMEM;
		return -1;
	}

	ver = CACHE_VERSION;
	APPEND_CACHE_DATA_INT(ver, &array);

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		flags = msginfo->flags.tmp_flags & MSG_CACHED_FLAG_MASK;

		APPEND_CACHE_DATA_INT(msginfo->msgnum, &array);
		APPEND_CACHE_DATA_INT(msginfo->size, &array);
		APPEND_CACHE_DATA_INT(msginfo->mtime, &array);
		APPEND_CACHE_DATA_INT(msginfo->date_t, &array);
		APPEND_CACHE_DATA_INT(flags, &array);

		APPEND_CACHE_DATA(msginfo->fromname, &array);

		APPEND_CACHE_DATA(msginfo->date, &array);
		APPEND_CACHE_DATA(msginfo->from, &array);
		APPEND_CACHE_DATA(msginfo->to, &array);
		APPEND_CACHE_DATA(msginfo->newsgroups, &array);
		APPEND_CACHE_DATA(msginfo->subject, &array);
		APPEND_CACHE_DATA(msginfo->msgid, &array);
		APPEND_CACHE_DATA(msginfo->inreplyto, &array);
	}

	if (pfs_alloc(array.len) < 0) {
		s_warning("can't allocate free disk space.\n");
		s_free(array.data);
		return -1;
	}

	cache_file = folder_item_get_cache_file(item);
	if ((fp = pfs_fopen(cache_file, "wb")) == NULL) {
		FILE_OP_ERROR(cache_file, "fopen");
		s_free(cache_file);
		s_free(array.data);
		return -1;
	}
	change_file_mode_rw(fp, cache_file);

	debug_print("writing cache: %s\n", item->path);

	pfs_fwrite(array.data, array.len, 1, fp);
	s_free(array.data);

	if (pfs_fclose(fp) == EOF) {
		FILE_OP_ERROR(cache_file, "fclose");
		s_free(cache_file);
		return -1;
	}
	s_free(cache_file);

	return 0;
}

#define MARK_ARRAY_SIZE		1024

/* The same for the marks, those in the queue too. NOTE: bug: the queue is emptied even if the file is not written */
gint procmsg_write_mark_list(FolderItem *item, GSList *mlist)
{
	GSList *cur;
	MsgInfo *msginfo;
	gchar *mark_file;
	PFSFile *fp;
	CacheArray array;
	gint ver;
	MsgPermFlags flags;

	if (item == NULL)
		errno = EINVAL;
	g_return_val_if_fail(item != NULL, -1);

	array.data = s_malloc(MARK_ARRAY_SIZE);
	array.len = 0;
	array.size = array.step = MARK_ARRAY_SIZE;
	if (!array.data) {
		errno = ENOMEM;
		return -1;
	}

	ver = MARK_VERSION;
	APPEND_CACHE_DATA_INT(ver, &array);

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		flags = msginfo->flags.perm_flags;

		APPEND_CACHE_DATA_INT(msginfo->msgnum, &array);
		APPEND_CACHE_DATA_INT(flags, &array);
	}

	while (item->mark_queue != NULL) {
		msginfo = (MsgInfo *)item->mark_queue->data;
		flags = msginfo->flags.perm_flags;
		APPEND_CACHE_DATA_INT(msginfo->msgnum, &array);
		APPEND_CACHE_DATA_INT(flags, &array);
		procmsg_msginfo_free(msginfo);
		item->mark_queue = s_slist_remove(item->mark_queue, msginfo);
	}

	if (pfs_alloc(array.len) < 0) {
		s_warning("can't allocate free disk space.\n");
		s_free(array.data);
		return -1;
	}

	mark_file = folder_item_get_mark_file(item);
	if ((fp = pfs_fopen(mark_file, "wb")) == NULL) {
		FILE_OP_ERROR(mark_file, "fopen");
		s_free(mark_file);
		s_free(array.data);
		return -1;
	}
	change_file_mode_rw(fp, mark_file);

	debug_print("writing mark: %s\n", item->path);

	pfs_fwrite(array.data, array.len, 1, fp);
	s_free(array.data);

	if (pfs_fclose(fp) == EOF) {
		FILE_OP_ERROR(mark_file, "fclose");
		s_free(mark_file);
		return -1;
	}
	s_free(mark_file);

	return 0;
}








void procmsg_flush_mark_queue(FolderItem *item, PFSFile *fp)
{
	MsgInfo *flaginfo;

	g_return_if_fail(item != NULL);
	g_return_if_fail(fp != NULL);

	while (item->mark_queue != NULL) {
		flaginfo = (MsgInfo *)item->mark_queue->data;
		procmsg_write_flags(flaginfo, fp);
		procmsg_msginfo_free(flaginfo);
		item->mark_queue = s_slist_remove(item->mark_queue, flaginfo);
	}
}

void procmsg_add_flags(FolderItem *item, gint num, MsgFlags flags)
{
	PFSFile *fp;
	MsgInfo msginfo;

	g_return_if_fail(item != NULL);

	if (item->opened) {
		MsgInfo *queue_msginfo;

		queue_msginfo = g_new0(MsgInfo, 1);
		queue_msginfo->msgnum = num;
		queue_msginfo->flags = flags;
		item->mark_queue = s_slist_append
			(item->mark_queue, queue_msginfo);
		return;
	}

	if ((fp = procmsg_open_mark_file(item, TRUE)) == NULL) {
		s_warning(_("can't open mark file\n"));
		return;
	}

	msginfo.msgnum = num;
	msginfo.flags = flags;

	procmsg_write_flags(&msginfo, fp);
	pfs_fclose(fp);
}

struct MarkSum {
	gint *new_num;
	gint *unread;
	gint *total;
	gint *min;
	gint *max;
	gint first;
};

static void mark_sum_func(gpointer key, gpointer value, gpointer data)
{
	MsgFlags *flags = value;
	gint num = GPOINTER_TO_INT(key);
	struct MarkSum *marksum = data;

	if (marksum->first <= num) {
		if (MSG_IS_NEW(*flags)) (*marksum->new_num)++;
		if (MSG_IS_UNREAD(*flags)) (*marksum->unread)++;
		if (num > *marksum->max) *marksum->max = num;
		if (num < *marksum->min || *marksum->min == 0) *marksum->min = num;
		(*marksum->total)++;
	}

	s_free(flags);
}

void procmsg_get_mark_sum(FolderItem *item,
			  gint *new_num, gint *unread, gint *total,
			  gint *min, gint *max,
			  gint first)
{
	GHashTable *mark_table;
	struct MarkSum marksum;

	*new_num = *unread = *total = *min = *max = 0;
	marksum.new_num = new_num;
	marksum.unread = unread;
	marksum.total  = total;
	marksum.min    = min;
	marksum.max    = max;
	marksum.first  = first;

	mark_table = procmsg_read_mark_file(item);

	if (mark_table) {
		s_hash_table_foreach(mark_table, mark_sum_func, &marksum);
		s_hash_table_destroy(mark_table);
	}
}

static GHashTable *procmsg_read_mark_file(FolderItem *item)
{
	PFSFile *fp;
	GHashTable *mark_table = NULL;
	gint num;
	MsgFlags *flags;
	MsgPermFlags perm_flags;

	if ((fp = procmsg_open_mark_file(item, FALSE)) == NULL)
		return NULL;

	mark_table = s_hash_table_new(NULL, s_direct_equal);

	while (pfs_fread(&num, sizeof(num), 1, fp) == 1) {
		if (pfs_fread(&perm_flags, sizeof(perm_flags), 1, fp) != 1) break;

		flags = s_hash_table_lookup(mark_table, GUINT_TO_POINTER(num));
		if (flags != NULL)
			s_free(flags);

		flags = g_new0(MsgFlags, 1);
		flags->perm_flags = perm_flags;

		s_hash_table_insert(mark_table, GUINT_TO_POINTER(num), flags);
	}

	pfs_fclose(fp);
	return mark_table;
}

PFSFile *procmsg_open_mark_file(FolderItem *item, gboolean append)
{
	gchar *markfile;
	PFSFile *fp;
	gint ver;

	markfile = folder_item_get_mark_file(item);

	if ((fp = pfs_fopen(markfile, "rb")) == NULL)
		debug_print(_("Mark file not found.\n"));
	else if (pfs_fread(&ver, sizeof(ver), 1, fp) != 1 || MARK_VERSION != ver) {
		debug_print(_("Mark version is different (%d != %d). "
			      "Discarding it.\n"), ver, MARK_VERSION);
		pfs_fclose(fp);
		fp = NULL;
	}

	/* read mode */
	if (append == FALSE) {
		s_free(markfile);
		return fp;
	}

	if (fp) {
		/* reopen with append mode */
		pfs_fclose(fp);
		if ((fp = pfs_fopen(markfile, "ab")) == NULL)
			s_warning(_("Can't open mark file with append mode.\n"));
	} else {
		/* open with overwrite mode if mark file doesn't exist or
		   version is different */
		if ((fp = pfs_fopen(markfile, "wb")) == NULL)
			s_warning(_("Can't open mark file with write mode.\n"));
		else {
			ver = MARK_VERSION;
			WRITE_CACHE_DATA_INT(ver, fp);
		}
	}

	s_free(markfile);
	return fp;
}

/* return the reversed thread tree */
GNode *procmsg_get_thread_tree(GSList *mlist)
{
	GNode *root, *parent, *node, *next;
	GHashTable *table;
	MsgInfo *msginfo;
	const gchar *msgid;

	root = s_node_new(NULL);
	table = s_hash_table_new(s_str_hash, s_str_equal);

	for (; mlist != NULL; mlist = mlist->next) {
		msginfo = (MsgInfo *)mlist->data;
		parent = root;

		if (msginfo->inreplyto) {
			parent = s_hash_table_lookup(table, msginfo->inreplyto);
			if (parent == NULL)
				parent = root;
		}
		node = s_node_insert_before
			(parent, parent == root ? parent->children : NULL,
			 s_node_new(msginfo));
		if ((msgid = msginfo->msgid) &&
		    s_hash_table_lookup(table, msgid) == NULL)
			s_hash_table_insert(table, (gchar *)msgid, node);
	}

	/* complete the unfinished threads */
	for (node = root->children; node != NULL; ) {
		next = node->next;
		msginfo = (MsgInfo *)node->data;
		if (msginfo->inreplyto) {
			parent = s_hash_table_lookup(table, msginfo->inreplyto);
			if (parent && parent != node) {
				s_node_unlink(node);
				s_node_insert_before
					(parent, parent->children, node);
			}
		}
		node = next;
	}

	s_hash_table_destroy(table);

	return root;
}

void procmsg_move_messages(GSList *mlist)
{
	GSList *cur, *movelist = NULL;
	MsgInfo *msginfo;
	FolderItem *dest = NULL;
	GHashTable *hash;

	if (!mlist) return;

	hash = procmsg_to_folder_hash_table_create(mlist);
	folder_item_scan_foreach(hash);
	s_hash_table_destroy(hash);

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		if (!dest) {
			dest = msginfo->to_folder;
			movelist = s_slist_append(movelist, msginfo);
		} else if (dest == msginfo->to_folder) {
			movelist = s_slist_append(movelist, msginfo);
		} else {
			folder_item_move_msgs_with_dest(dest, movelist);
			s_slist_free(movelist);
			movelist = NULL;
			dest = msginfo->to_folder;
			movelist = s_slist_append(movelist, msginfo);
		}
	}

	if (movelist) {
		folder_item_move_msgs_with_dest(dest, movelist);
		s_slist_free(movelist);
	}
}

void procmsg_copy_messages(GSList *mlist)
{
	GSList *cur, *copylist = NULL;
	MsgInfo *msginfo;
	FolderItem *dest = NULL;
	GHashTable *hash;

	if (!mlist) return;

	hash = procmsg_to_folder_hash_table_create(mlist);
	folder_item_scan_foreach(hash);
	s_hash_table_destroy(hash);

	for (cur = mlist; cur != NULL; cur = cur->next) {
		msginfo = (MsgInfo *)cur->data;
		if (!dest) {
			dest = msginfo->to_folder;
			copylist = s_slist_append(copylist, msginfo);
		} else if (dest == msginfo->to_folder) {
			copylist = s_slist_append(copylist, msginfo);
		} else {
			folder_item_copy_msgs_with_dest(dest, copylist);
			s_slist_free(copylist);
			copylist = NULL;
			dest = msginfo->to_folder;
			copylist = s_slist_append(copylist, msginfo);
		}
	}

	if (copylist) {
		folder_item_copy_msgs_with_dest(dest, copylist);
		s_slist_free(copylist);
	}
}


gchar *procmsg_get_message_file_path(MsgInfo *msginfo)
{
	gchar *path, *file;

	g_return_val_if_fail(msginfo != NULL, NULL);

	if (msginfo->plaintext_file)
		file = s_strdup(msginfo->plaintext_file);
	else {
		path = folder_item_get_path(msginfo->folder);
		file = s_strconcat(path, G_DIR_SEPARATOR_S,
				   itos(msginfo->msgnum), NULL);
		s_free(path);
	}

	return file;
}

gchar *procmsg_get_message_file(MsgInfo *msginfo)
{
	gchar *filename = NULL;

	g_return_val_if_fail(msginfo != NULL, NULL);

	filename = folder_item_fetch_msg(msginfo->folder, msginfo->msgnum);
	if (!filename)
		s_warning(_("can't fetch message %d\n"), msginfo->msgnum);

	return filename;
}

PFSFile *procmsg_open_message(MsgInfo *msginfo)
{
	PFSFile *fp;
	gchar *file;

	g_return_val_if_fail(msginfo != NULL, NULL);

	file = procmsg_get_message_file_path(msginfo);
	g_return_val_if_fail(file != NULL, NULL);

	if (!is_file_exist(file)) {
		s_free(file);
		file = procmsg_get_message_file(msginfo);
		g_return_val_if_fail(file != NULL, NULL);
	}

	if ((fp = pfs_fopen(file, "rb")) == NULL) {
		FILE_OP_ERROR(file, "fopen");
		s_free(file);
		return NULL;
	}

	s_free(file);

	if (MSG_IS_QUEUED(msginfo->flags)) {
		gchar buf[BUFFSIZE];

		while (pfs_fgets(buf, sizeof(buf), fp) != NULL)
			if (buf[0] == '\r' || buf[0] == '\n') break;
	}

	return fp;
}

#if USE_GPGME
PFSFile *procmsg_open_message_decrypted(MsgInfo *msginfo, MimeInfo **mimeinfo)
{
	PFSFile *fp;
	MimeInfo *mimeinfo_;

	g_return_val_if_fail(msginfo != NULL, NULL);

	if (mimeinfo) *mimeinfo = NULL;

	if ((fp = procmsg_open_message(msginfo)) == NULL) return NULL;

	mimeinfo_ = procmime_scan_mime_header(fp);
	if (!mimeinfo_) {
		pfs_fclose(fp);
		return NULL;
	}

	if (!MSG_IS_ENCRYPTED(msginfo->flags) &&
	    rfc2015_is_encrypted(mimeinfo_)) {
		MSG_SET_TMP_FLAGS(msginfo->flags, MSG_ENCRYPTED);
	}

	if (MSG_IS_ENCRYPTED(msginfo->flags) &&
	    !msginfo->plaintext_file &&
	    !msginfo->decryption_failed) {
		rfc2015_decrypt_message(msginfo, mimeinfo_, fp);
		if (msginfo->plaintext_file &&
		    !msginfo->decryption_failed) {
			pfs_fclose(fp);
			procmime_mimeinfo_free_all(mimeinfo_);
			if ((fp = procmsg_open_message(msginfo)) == NULL)
				return NULL;
			mimeinfo_ = procmime_scan_mime_header(fp);
			if (!mimeinfo_) {
				pfs_fclose(fp);
				return NULL;
			}
		}
	}

	if (mimeinfo) *mimeinfo = mimeinfo_;
	return fp;
}
#endif

gboolean procmsg_msg_exist(MsgInfo *msginfo)
{
	gchar *path;
	gboolean ret;

	if (!msginfo) return FALSE;

	path = folder_item_get_path(msginfo->folder);
	change_dir(path);
	ret = !folder_item_is_msg_changed(msginfo->folder, msginfo);
	s_free(path);

	return ret;
}

void procmsg_empty_trash(void)
{
	FolderItem *trash;
	GList *cur;

	for (cur = folder_get_list(); cur != NULL; cur = cur->next) {
		trash = FOLDER(cur->data)->trash;
		if (trash && trash->total > 0)
			folder_item_remove_all_msg(trash);
	}
}

gint procmsg_send_queue(FolderItem *queue, gboolean save_msgs)
{
	gint i;
	gint ret = 0;

	if (!queue)
		queue = folder_get_default_queue();
	g_return_val_if_fail(queue != NULL, -1);

	folder_item_scan(queue);
	if (queue->last_num < 0) return -1;
	else if (queue->last_num == 0) return 0;

	for (i = 1; i <= queue->last_num; i++) {
		gchar *file;

		file = folder_item_fetch_msg(queue, i);
		if (file) {
			if (send_message_queue(file) < 0) {
				s_warning(_("Sending queued message %d failed.\n"), i);
				ret = -1;
			} else {
				if (save_msgs)
					procmsg_save_to_outbox
						(queue->folder->outbox,
						 file, TRUE);
				folder_item_remove_msg(queue, i);
			}
			s_free(file);
		}
	}

	return ret;
}

gint procmsg_save_to_outbox(FolderItem *outbox, const gchar *file,
			    gboolean is_queued)
{
	gint num;
	PFSFile *fp;
	MsgFlags flag = {0, 0};

	debug_print("saving sent message...\n");

	g_return_val_if_fail(file != NULL, -1);

	if (!outbox)
		outbox = folder_get_default_outbox();
	g_return_val_if_fail(outbox != NULL, -1);

	/* remove queueing headers */
	if (is_queued) {
		gchar tmp[MAXPATHLEN + 1];
		gchar buf[BUFFSIZE];
		PFSFile *outfp;

		if (pfs_alloc(get_file_size(file)) < 0) {
			s_warning("can't allocate free disk space.\n");
			return -1;
		}

		snprintf(tmp, sizeof(tmp), "%s%ctmpmsg.out.%08x",
			   get_rc_dir(), G_DIR_SEPARATOR, (guint)random());
		if ((fp = pfs_fopen(file, "rb")) == NULL) {
			FILE_OP_ERROR(file, "fopen");
			return -1;
		}
		if ((outfp = pfs_fopen(tmp, "wb")) == NULL) {
			FILE_OP_ERROR(tmp, "fopen");
			pfs_fclose(fp);
			return -1;
		}
		while (pfs_fgets(buf, sizeof(buf), fp) != NULL)
			if (buf[0] == '\r' || buf[0] == '\n') break;
		while (pfs_fgets(buf, sizeof(buf), fp) != NULL)
			pfs_fputs(buf, outfp);
		pfs_fclose(outfp);
		pfs_fclose(fp);

		folder_item_scan(outbox);
		if ((num = folder_item_add_msg(outbox, tmp, TRUE)) < 0) {
			s_warning("can't save message\n");
			pfs_unlink(tmp);
			return -1;
		}
	} else {
		folder_item_scan(outbox);
		if ((num = folder_item_add_msg(outbox, file, FALSE)) < 0) {
			s_warning("can't save message\n");
			return -1;
		}
	}

	procmsg_add_flags(outbox, num, flag);

	return 0;
}






void procmsg_print_message(MsgInfo *msginfo, const gchar *cmdline)
{
	static const gchar *def_cmd = "lpr %s";
	static guint id = 0;
	gchar *prtmp;
	PFSFile *tmpfp, *prfp;
	gchar buf[1024];
	gchar *p;

	g_return_if_fail(msginfo);

	if ((tmpfp = procmime_get_first_text_content(msginfo)) == NULL) {
		s_warning(_("Can't get text part\n"));
		return;
	}

	prtmp = s_strdup_printf("%s%cprinttmp.%08x",
				get_mime_tmp_dir(), G_DIR_SEPARATOR, id++);

	if ((prfp = pfs_fopen(prtmp, "wb")) == NULL) {
		FILE_OP_ERROR(prtmp, "fopen");
		s_free(prtmp);
		pfs_fclose(tmpfp);
		return;
	}

	if (msginfo->date) pfs_fprintf(prfp, "Date: %s\n", msginfo->date);
	if (msginfo->from) pfs_fprintf(prfp, "From: %s\n", msginfo->from);
	if (msginfo->to)   pfs_fprintf(prfp, "To: %s\n", msginfo->to);
	if (msginfo->newsgroups)
		pfs_fprintf(prfp, "Newsgroups: %s\n", msginfo->newsgroups);
	if (msginfo->subject) pfs_fprintf(prfp, "Subject: %s\n", msginfo->subject);
	pfs_fputc('\n', prfp);

	while (pfs_fgets(buf, sizeof(buf), tmpfp) != NULL)
		pfs_fputs(buf, prfp);

	pfs_fclose(prfp);
	pfs_fclose(tmpfp);

	if (cmdline && (p = strchr(cmdline, '%')) && *(p + 1) == 's' &&
	    !strchr(p + 2, '%'))
		snprintf(buf, sizeof(buf) - 1, cmdline, prtmp);
	else {
		if (cmdline)
			s_warning(_("Print command line is invalid: `%s'\n"),
				  cmdline);
		snprintf(buf, sizeof(buf) - 1, def_cmd, prtmp);
	}

	s_free(prtmp);

	s_strchomp(buf);
	if (buf[strlen(buf) - 1] != '&') strcat(buf, "&");
	system(buf);
}

MsgInfo *procmsg_msginfo_copy(MsgInfo *msginfo)
{
	MsgInfo *newmsginfo;

	if (msginfo == NULL) return NULL;

	newmsginfo = g_new0(MsgInfo, 1);

#define MEMBCOPY(mmb)	newmsginfo->mmb = msginfo->mmb
#define MEMBDUP(mmb)	newmsginfo->mmb = msginfo->mmb ? \
			s_strdup(msginfo->mmb) : NULL

	MEMBCOPY(msgnum);
	MEMBCOPY(size);
	MEMBCOPY(mtime);
	MEMBCOPY(date_t);
	MEMBCOPY(flags);

	MEMBDUP(fromname);

	MEMBDUP(date);
	MEMBDUP(from);
	MEMBDUP(to);
	MEMBDUP(cc);
	MEMBDUP(newsgroups);
	MEMBDUP(subject);
	MEMBDUP(msgid);
	MEMBDUP(inreplyto);

	MEMBCOPY(folder);
	MEMBCOPY(to_folder);

	MEMBDUP(xface);

	return newmsginfo;
}

void procmsg_msginfo_free(MsgInfo *msginfo)
{
	if (msginfo == NULL) return;

	s_free(msginfo->xface);

	s_free(msginfo->fromname);

	s_free(msginfo->date);
	s_free(msginfo->from);
	s_free(msginfo->to);
	s_free(msginfo->cc);
	s_free(msginfo->newsgroups);
	s_free(msginfo->subject);
	s_free(msginfo->msgid);
	s_free(msginfo->inreplyto);

	s_free(msginfo);
}

static gint procmsg_cmp_msgnum(gconstpointer a, gconstpointer b)
{
	const MsgInfo *msginfo = a;
	const guint msgnum = GPOINTER_TO_UINT(b);

	if (!msginfo)
		return -1;

	return msginfo->msgnum - msgnum;
}

gint procmsg_cmp_msgnum_for_sort(gconstpointer a, gconstpointer b)
{
	const MsgInfo *msginfo1 = a;
	const MsgInfo *msginfo2 = b;

	if (!msginfo1)
		return -1;
	if (!msginfo2)
		return -1;

	return msginfo1->msgnum - msginfo2->msgnum;
}

static gint procmsg_cmp_flag_msgnum(gconstpointer a, gconstpointer b)
{
	const FlagInfo *finfo = a;
	const guint msgnum = GPOINTER_TO_UINT(b);

	if (!finfo)
		return -1;

	return finfo->msgnum - msgnum;
}

#define CMP_FUNC_DEF(func_name, val)					\
static gint func_name(gconstpointer a, gconstpointer b)			\
{									\
	const MsgInfo *msginfo1 = a;					\
	const MsgInfo *msginfo2 = b;					\
	gint ret;							\
									\
	if (!msginfo1 || !msginfo2)					\
		return -1;						\
									\
	ret = (val);							\
	if (ret == 0)							\
		ret = msginfo1->date_t - msginfo2->date_t;		\
									\
	return ret * (cmp_func_sort_type == SORT_ASCENDING ? 1 : -1);	\
}

CMP_FUNC_DEF(procmsg_cmp_by_mark,
	     MSG_IS_MARKED(msginfo1->flags) - MSG_IS_MARKED(msginfo2->flags))
CMP_FUNC_DEF(procmsg_cmp_by_unread,
	     MSG_IS_UNREAD(msginfo1->flags) - MSG_IS_UNREAD(msginfo2->flags))
CMP_FUNC_DEF(procmsg_cmp_by_mime,
	     MSG_IS_MIME(msginfo1->flags) - MSG_IS_MIME(msginfo2->flags))
CMP_FUNC_DEF(procmsg_cmp_by_label,
	     MSG_GET_COLORLABEL(msginfo1->flags) -
	     MSG_GET_COLORLABEL(msginfo2->flags))

CMP_FUNC_DEF(procmsg_cmp_by_number, msginfo1->msgnum - msginfo2->msgnum)
CMP_FUNC_DEF(procmsg_cmp_by_size, msginfo1->size - msginfo2->size)

#undef CMP_FUNC_DEF
#define CMP_FUNC_DEF(func_name, var_name, cmp_func)			\
static gint func_name(gconstpointer a, gconstpointer b)			\
{									\
	const MsgInfo *msginfo1 = a;					\
	const MsgInfo *msginfo2 = b;					\
	gint ret;							\
									\
	ret = cmp_func(msginfo1->var_name ? msginfo1->var_name : "",	\
		       msginfo2->var_name ? msginfo2->var_name : "");	\
	if (ret == 0)							\
		ret = msginfo1->date_t - msginfo2->date_t;		\
									\
	return ret * (cmp_func_sort_type == SORT_ASCENDING ? 1 : -1);	\
}

CMP_FUNC_DEF(procmsg_cmp_by_from, fromname, strcasecmp)
CMP_FUNC_DEF(procmsg_cmp_by_to, to, strcasecmp)

static gint procmsg_cmp_by_date(gconstpointer a, gconstpointer b)
{
	const MsgInfo *msginfo1 = a;
	const MsgInfo *msginfo2 = b;
	gint ret;

	if (!msginfo1 || !msginfo2)
		return -1;

	ret = msginfo1->date_t - msginfo2->date_t;
	if (ret == 0)
		return procmsg_cmp_by_from(a, b);

	return ret * (cmp_func_sort_type == SORT_ASCENDING ? 1 : -1);
}

CMP_FUNC_DEF(procmsg_cmp_by_subject, subject, subject_compare_for_sort)

#undef CMP_FUNC_DEF
