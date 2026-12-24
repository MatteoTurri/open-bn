/*
 * CDataFolder: the list of the messages of a folder is read when it is first needed and kept in the data of its
 * FolderItem.
 */

#pragma implementation

#include "datafolder.h"
#include <errno.h>
#include <string.h>

extern "C" {
#include "account.h"
#include "pfsfile.h"
#include "procheader.h"
}

/* Returns the element at index, NULL after the end of the list. */
static inline GSList *l_GetNth(GSList *list, int index)
{
	for (int i = 0; i < index; i++)
		if (list != NULL)
			list = list->next;
	return list;
}

CDataFolder::CDataFolder() : m_mutex(NULL)
{
	m_folder = NULL;
	m_errno = 0;
	Inter_Init();
}

CDataFolder::~CDataFolder()
{
	Inter_Delete();
}

BOOL CDataFolder::Inter_Init()
{
	return Inter_CreateFolder("Mailbox", MAILBOX_DIR);
}

void CDataFolder::Inter_Delete()
{
	Inter_DeleteFolder();
}

/* Reads the mailbox from the folder list, or creates it with its five folders if there is no list. */
BOOL CDataFolder::Inter_CreateFolder(const char *name, const char *path)
{
	FolderItem *root;
	FolderItem *item;

	if (m_folder != NULL)
		return TRUE;
	if (folder_read_list() == 0) {
		m_folder = (Folder *)folder_get_list()->data;
		m_folder->inbox->data = NULL;
		m_folder->outbox->data = NULL;
		m_folder->draft->data = NULL;
		m_folder->queue->data = NULL;
		m_folder->trash->data = NULL;
	} else {
		m_folder = folder_new(F_MH, name, path);
		if (m_folder == NULL)
			goto error;
		m_folder->account = cur_account;
		root = FOLDER_ITEM(m_folder->node->data);
		item = Inter_CreateFolderItem(root, F_INBOX, FOLDER_NAME_INBOX, FOLDER_NAME_INBOX);
		if (item == NULL)
			goto error;
		m_folder->inbox = item;
		item = Inter_CreateFolderItem(root, F_OUTBOX, FOLDER_NAME_OUTBOX, FOLDER_NAME_OUTBOX);
		if (item == NULL)
			goto error;
		m_folder->outbox = item;
		item = Inter_CreateFolderItem(root, F_DRAFT, FOLDER_NAME_DRAFT, FOLDER_NAME_DRAFT);
		if (item == NULL)
			goto error;
		m_folder->draft = item;
		item = Inter_CreateFolderItem(root, F_QUEUE, FOLDER_NAME_QUEUE, FOLDER_NAME_QUEUE);
		if (item == NULL)
			goto error;
		m_folder->queue = item;
		item = Inter_CreateFolderItem(root, F_TRASH, FOLDER_NAME_TRASH, FOLDER_NAME_TRASH);
		if (item == NULL)
			goto error;
		m_folder->trash = item;
		folder_add(m_folder);
		folder_write_list();
	}
	return TRUE;

error:
	Inter_DeleteFolder();
	return FALSE;
}

/* Writes the folder list and frees the mailbox; the files stay. */
void CDataFolder::Inter_DeleteFolder()
{
	if (m_folder != NULL) {
		folder_write_list();
		folder_destroy(m_folder);
		m_folder = NULL;
	}
}

/* Creates a folder, sorted by date with the newest message first. Returns NULL on error. */
FolderItem *CDataFolder::Inter_CreateFolderItem(FolderItem *parent, SpecialFolderItemType stype, const char *name,
    const char *path)
{
	BOOL error = parent == NULL || stype < F_NORMAL || stype > F_TRASH || name == NULL || path == NULL;
	FolderItem *item;

	if (error)
		return NULL;
	item = folder_item_new(name, path);
	if (item == NULL)
		return NULL;
	item->stype = stype;
	item->sort_key = SORT_BY_DATE;
	item->sort_type = SORT_DESCENDING;
	item->data = NULL;
	folder_item_append(parent, item);
	folder_item_scan(item);
	return item;
}

/*
 * Reads the list of the messages again, from the files of the messages if rescan is set, and writes the cache and the
 * marks of the folder if write is. Returns FALSE if they cannot be written.
 */
BOOL CDataFolder::Inter_UpdateHeaderList(eFOLDER_ITEM_TYPE type, BOOL write, BOOL rescan)
{
	BOOL result = TRUE;
	FolderItem *item = Inter_GetFolderItem(type);

	if (item == NULL)
		return FALSE;
	if (item->data != NULL) {
		procmsg_msg_list_free((GSList *)item->data);
		item->data = NULL;
	}
	if (rescan == TRUE)
		item->mtime = 0;
	item->data = folder_item_get_msg_list(Inter_GetFolderItem(type), TRUE);
	if (write == TRUE) {
		if (procmsg_write_cache_list(item, (GSList *)item->data) == -1) {
			m_errno = errno;
			result = FALSE;
			item->mtime = 0;
		}
		if (procmsg_write_mark_list(item, (GSList *)item->data) == -1) {
			m_errno = errno;
			result = FALSE;
		}
	}
	folder_write_list();
	return result;
}

void CDataFolder::Inter_DeleteMsgInfo(MsgInfo *info)
{
	if (info != NULL)
		procmsg_msginfo_free(info);
}

/* Returns the list of the messages of a folder, reading it if it is not in memory. */
GSList *CDataFolder::Inter_GetUserData(FolderItem *item)
{
	GSList *list;

	if (item == NULL)
		return NULL;
	list = (GSList *)item->data;
	if (list == NULL) {
		list = folder_item_get_msg_list(item, TRUE);
		item->data = list;
	}
	return list;
}

/* Returns a copy, for Inter_DeleteMsgInfo. */
MsgInfo *CDataFolder::Inter_GetMsgInfo(eFOLDER_ITEM_TYPE type, int index)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;

	if (item == NULL)
		return NULL;
	if (item->data == NULL && Inter_GetUserData(item) == NULL)
		return NULL;
	list = l_GetNth((GSList *)item->data, index);
	if (list != NULL)
		return procmsg_msginfo_copy((MsgInfo *)list->data);
	return NULL;
}

/* Adds the message of a file, which is removed if remove_source is set. */
int CDataFolder::Inter_AddMsgFile(eFOLDER_ITEM_TYPE type, char *file, BOOL remove_source, BOOL write, BOOL update)
{
	FolderItem *item = Inter_GetFolderItem(type);
	int number;

	if (item == NULL)
		return -1;
	number = folder_item_add_msg(item, file, remove_source);
	if (update == TRUE)
		Inter_UpdateHeaderList(type, write, TRUE);
	return number;
}

int CDataFolder::Inter_CopyMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index)
{
	FolderItem *item = Inter_GetFolderItem(dest);

	if (item != NULL) {
		MsgInfo *info = Inter_GetMsgInfo(src, index);

		if (info != NULL) {
			int number = folder_item_copy_msg(item, info);

			Inter_DeleteMsgInfo(info);
			Inter_UpdateHeaderList(dest, TRUE, TRUE);
			return number;
		}
	}
	return -1;
}

int CDataFolder::Inter_MoveMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index)
{
	FolderItem *item = Inter_GetFolderItem(dest);

	if (item != NULL) {
		MsgInfo *info = Inter_GetMsgInfo(src, index);

		if (info != NULL) {
			int number = folder_item_move_msg(item, info);

			Inter_DeleteMsgInfo(info);
			Inter_UpdateHeaderList(dest, TRUE, TRUE);
			Inter_UpdateHeaderList(src, TRUE, TRUE);
			return number;
		}
	}
	return -1;
}

/* Moves a message just sent, by its number, from the queue to the sent mail. */
int CDataFolder::Inter_MoveMsgQueue2Out(int number, BOOL write, BOOL update)
{
	FolderItem *outbox;
	FolderItem *queue;
	char *file;
	int result;

	if ((outbox = Inter_GetFolderItem(FOLDER_ITEM_OUTBOX)) == NULL
	    || (queue = Inter_GetFolderItem(FOLDER_ITEM_QUEUE)) == NULL)
		return -1;
	file = folder_item_fetch_msg(queue, number);
	result = procmsg_save_to_outbox(outbox, file, TRUE);
	if (result >= 0) {
		result = folder_item_remove_msg(queue, number);
		if (result >= 0) {
			if (update == TRUE) {
				Inter_UpdateHeaderList(FOLDER_ITEM_OUTBOX, write, TRUE);
				Inter_UpdateHeaderList(FOLDER_ITEM_QUEUE, write, TRUE);
			}
			if (file != NULL)
				s_free(file);
			return outbox->last_num;
		}
	}
	if (file != NULL)
		s_free(file);
	m_errno = errno;
	return result;
}

BOOL CDataFolder::Inter_RemoveMsg(eFOLDER_ITEM_TYPE type, int index)
{
	FolderItem *item;
	MsgInfo *info;
	BOOL result;

	if ((item = Inter_GetFolderItem(type)) == NULL || (info = Inter_GetMsgInfo(type, index)) == NULL)
		return FALSE;
	result = folder_item_remove_msg(item, info->msgnum) == 0;
	Inter_DeleteMsgInfo(info);
	if (result == TRUE)
		result = Inter_UpdateHeaderList(type, TRUE, TRUE);
	return result;
}

BOOL CDataFolder::Inter_RemoveAllMsg(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	BOOL result;

	if (item == NULL)
		return FALSE;
	result = folder_item_remove_all_msg(item) == 0;
	if (result == TRUE)
		result = Inter_UpdateHeaderList(type, TRUE, TRUE);
	return result;
}

/* Writes the headers of the messages of a folder to its cache file. Returns -1 on error, -2 if there is no folder. */
int CDataFolder::Inter_WriteCache(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	int result;

	if (item == NULL)
		return -2;
	result = procmsg_write_cache_list(item, (GSList *)item->data);
	if (result == -1) {
		m_errno = errno;
		item->mtime = 0;
	}
	return result;
}

/* Writes the flags of the messages of a folder to its mark file. Returns -1 on error, -2 if there is no folder. */
int CDataFolder::Inter_WriteMark(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	int result;

	if (item == NULL)
		return -2;
	result = procmsg_write_mark_list(item, (GSList *)item->data);
	if (result == -1)
		m_errno = errno;
	return result;
}

FolderItem *CDataFolder::Inter_GetFolderItem(eFOLDER_ITEM_TYPE type)
{
	switch (type) {
	case FOLDER_ITEM_INBOX:
		return folder_get_default_inbox();
	case FOLDER_ITEM_OUTBOX:
		return folder_get_default_outbox();
	case FOLDER_ITEM_DRAFT:
		return folder_get_default_draft();
	case FOLDER_ITEM_QUEUE:
		return folder_get_default_queue();
	case FOLDER_ITEM_TRASH:
		return folder_get_default_trash();
	}
	return NULL;
}

/* Returns the number of messages of a folder, -1 if there is no folder. */
int CDataFolder::Inter_GetMsgMax(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;
	int count;

	if (item == NULL)
		return -1;
	list = Inter_GetUserData(item);
	for (count = 0; list != NULL; list = list->next)
		count++;
	return count;
}

/* Returns the number of unread messages of a folder, -1 if there is no folder. */
int CDataFolder::Inter_GetMsgUnreadNum(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;
	int count;

	if (item == NULL)
		return -1;
	list = Inter_GetUserData(item);
	for (count = 0; list != NULL; list = list->next) {
		MsgInfo *info = (MsgInfo *)list->data;

		if (MSG_IS_UNREAD(info->flags))
			count++;
	}
	return count;
}

/* Writes the numbers of the messages of a folder, in the order of the list. Returns FALSE if they are more than max. */
BOOL CDataFolder::Inter_GetMsgNumber(eFOLDER_ITEM_TYPE type, int *numbers, int max)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;
	int count;

	if (item != NULL) {
		list = Inter_GetUserData(item);
		for (count = 0; list != NULL; list = list->next) {
			if (count >= max)
				return FALSE;
			numbers[count++] = ((MsgInfo *)list->data)->msgnum;
		}
		return TRUE;
	}
	return FALSE;
}

BOOL CDataFolder::Inter_GetMsgDate(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);

	if (info == NULL)
		return FALSE;
	buf[0] = '\0';
	if (info->date != NULL) {
		strncpy(buf, info->date, size);
		buf[size - 1] = '\0';
	}
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

/* Writes nothing: returns whether the message exists and buf is not NULL. */
BOOL CDataFolder::Inter_GetMsgTimeStamp(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);
	BOOL result;

	if (info == NULL)
		return FALSE;
	result = buf != NULL;
	Inter_DeleteMsgInfo(info);
	return result;
}

BOOL CDataFolder::Inter_GetMsgTo(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);

	if (info == NULL)
		return FALSE;
	buf[0] = '\0';
	if (info->to != NULL) {
		strncpy(buf, info->to, size);
		buf[size - 1] = '\0';
	}
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

/* Reads a header from the file of the message; name ends with a colon. Returns FALSE if the header is not there. */
BOOL CDataFolder::Inter_GetHeaderField(eFOLDER_ITEM_TYPE type, char *name, int index, char *buf, int size)
{
	HeaderEntry hentry[2]; /* the header and the end of the list */
	HeaderEntry *list = hentry;
	BOOL result = FALSE;
	MsgInfo *info;
	PFSFile *fp;

	memset(list, 0, sizeof(hentry));
	if (buf == NULL || name == NULL)
		return FALSE;
	hentry[0].name = s_strdup(name);
	info = Inter_GetMsgInfo(type, index);
	if (info == NULL)
		return FALSE; /* NOTE: bug: the copy of the name is not freed, and below neither is info */
	fp = procmsg_open_message(info);
	if (fp == NULL)
		return FALSE;
	procheader_get_header_fields(fp, list);
	buf[0] = '\0';
	if (hentry[0].body != NULL) {
		strncpy(buf, hentry[0].body, size);
		buf[size - 1] = '\0';
		result = TRUE;
	}
	if (hentry[0].name != NULL)
		s_free(hentry[0].name);
	if (hentry[0].body != NULL)
		s_free(hentry[0].body);
	Inter_DeleteMsgInfo(info);
	pfs_fclose(fp);
	return result;
}

/* Leaves *flags as it is if there is no such message. */
void CDataFolder::GetMsgFlags(FolderItem *item, MsgFlags *flags, int index)
{
	GSList *list = l_GetNth(Inter_GetUserData(item), index);

	if (list != NULL)
		*flags = ((MsgInfo *)list->data)->flags;
}

BOOL CDataFolder::Inter_GetMsgFlag(eFOLDER_ITEM_TYPE type, int index, MsgPermFlags flag)
{
	MsgFlags flags; /* NOTE: bug: not set if there is no such message */

	GetMsgFlags(Inter_GetFolderItem(type), &flags, index);
	return (flags.perm_flags & flag) != 0;
}

/* Sets or clears a flag of a message, in the list and in the mark file. */
BOOL CDataFolder::Inter_SetMsgFlag(eFOLDER_ITEM_TYPE type, int index, BOOL set, MsgPermFlags flag)
{
	FolderItem *item = Inter_GetFolderItem(type);
	MsgInfo *info = Inter_GetMsgInfo(type, index); /* NOTE: bug: never freed */
	GSList *list;
	MsgFlags flags;

	if (info == NULL)
		return FALSE;
	list = Inter_GetUserData(item);
	GetMsgFlags(item, &flags, index);
	if (set)
		flags.perm_flags = (MsgPermFlags)(flags.perm_flags | flag);
	else
		flags.perm_flags = (MsgPermFlags)(flags.perm_flags & ~flag);
	procmsg_add_flags(item, info->msgnum, flags);
	list = l_GetNth(list, index);
	if (list != NULL)
		((MsgInfo *)list->data)->flags = flags;
	return TRUE;
}

BOOL CDataFolder::Inter_SetSort(eFOLDER_ITEM_TYPE type, FolderSortKey key, FolderSortType order)
{
	FolderItem *item = Inter_GetFolderItem(type);

	if (item != NULL) {
		item->sort_key = key;
		item->sort_type = order;
		return Inter_UpdateHeaderList(type, TRUE, FALSE);
	}
	return FALSE;
}

FolderSortKey CDataFolder::Inter_GetSortKey(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	FolderSortKey key = SORT_BY_NONE;

	if (item != NULL)
		key = item->sort_key;
	return key;
}

FolderSortType CDataFolder::Inter_GetSortOrder(eFOLDER_ITEM_TYPE type)
{
	FolderItem *item = Inter_GetFolderItem(type);
	FolderSortType order = SORT_ASCENDING;

	if (item != NULL)
		order = item->sort_type;
	return order;
}

/* Sorts all the folders. */
BOOL CDataFolder::Inter_SetSort(FolderSortKey key, FolderSortType order)
{
	Inter_SetSort(FOLDER_ITEM_INBOX, key, order);
	Inter_SetSort(FOLDER_ITEM_OUTBOX, key, order);
	Inter_SetSort(FOLDER_ITEM_DRAFT, key, order);
	Inter_SetSort(FOLDER_ITEM_QUEUE, key, order);
	Inter_SetSort(FOLDER_ITEM_TRASH, key, order);
	return TRUE;
}

BOOL CDataFolder::Inter_GetMsgFrom(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);

	if (info == NULL)
		return FALSE;
	buf[0] = '\0';
	if (info->from != NULL) {
		strncpy(buf, info->from, size);
		buf[size - 1] = '\0';
	}
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

BOOL CDataFolder::Inter_GetMsgSubject(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);

	if (info == NULL)
		return FALSE;
	buf[0] = '\0';
	if (info->subject != NULL) {
		strncpy(buf, info->subject, size);
		buf[size - 1] = '\0';
	}
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

/* Reads the first text part of a message, at most size bytes; no '\0' is added. */
BOOL CDataFolder::Inter_GetMsgText(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	BOOL result = FALSE;
	MsgInfo *info = Inter_GetMsgInfo(type, index);
	PFSFile *fp;

	if (info == NULL)
		return FALSE;
	fp = procmime_get_first_text_content(info);
	if (fp != NULL) {
		pfs_fread(buf, 1, size, fp);
		result = TRUE;
		pfs_fclose(fp);
	}
	Inter_DeleteMsgInfo(info);
	return result;
}

/* Returns the size of the first text part of a message, -1 on error. */
int CDataFolder::Inter_GetMsgTextSize(eFOLDER_ITEM_TYPE type, int index)
{
	int size = -1;
	MsgInfo *info = Inter_GetMsgInfo(type, index);
	PFSFile *fp;

	if (info == NULL)
		return -1;
	fp = procmime_get_first_text_content(info);
	if (fp != NULL) {
		pfs_fseek(fp, 0, SEEK_END);
		size = pfs_ftell(fp);
		pfs_fclose(fp);
	}
	Inter_DeleteMsgInfo(info);
	return size;
}

BOOL CDataFolder::Inter_GetMsgPath(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
{
	BOOL result = FALSE;
	MsgInfo *info = Inter_GetMsgInfo(type, index);
	char *file;

	if (info == NULL)
		return FALSE;
	file = procmsg_get_message_file(info);
	if (file != NULL) {
		strncpy(buf, file, size);
		buf[size - 1] = '\0';
		result = TRUE;
		s_free(file);
	}
	Inter_DeleteMsgInfo(info);
	return result;
}

BOOL CDataFolder::Inter_GetMsgPathFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, char *buf, int size)
{
	BOOL result = FALSE;
	FolderItem *item = Inter_GetFolderItem(type);
	char *file;

	if (item == NULL)
		return FALSE;
	file = folder_item_fetch_msg(item, number);
	if (file != NULL) {
		strncpy(buf, file, size);
		buf[size - 1] = '\0';
		result = TRUE;
		s_free(file);
	}
	return result;
}

/* Sets *size to the size of a message in bytes, -1 on error. */
BOOL CDataFolder::Inter_GetMsgSize(eFOLDER_ITEM_TYPE type, int index, int *size)
{
	MsgInfo *info;

	if (size == NULL)
		return FALSE;
	*size = -1;
	info = Inter_GetMsgInfo(type, index);
	if (info == NULL)
		return FALSE;
	*size = info->size;
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

BOOL CDataFolder::Inter_GetMsgSizeFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, int *size)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;

	if (size == NULL)
		return FALSE;
	*size = -1;
	if (item == NULL)
		return FALSE;
	for (list = Inter_GetUserData(item); list != NULL; list = list->next) {
		MsgInfo *info = (MsgInfo *)list->data;

		if (info->msgnum == number) {
			*size = info->size;
			return TRUE;
		}
	}
	return FALSE;
}

/* The caller frees mime, the tree of the parts of the message. */
BOOL CDataFolder::Inter_GetMimeInfo(eFOLDER_ITEM_TYPE type, int index, MimeInfo *&mime)
{
	MsgInfo *info = Inter_GetMsgInfo(type, index);

	if (info == NULL)
		return FALSE;
	mime = procmime_scan_message(info);
	if (mime == NULL)
		return FALSE; /* NOTE: bug: info is not freed */
	Inter_DeleteMsgInfo(info);
	return TRUE;
}

/* Returns the index of a message, -1 if it is not in the folder. */
int CDataFolder::Inter_GetLineFromMsgNumber(eFOLDER_ITEM_TYPE type, int number)
{
	FolderItem *item = Inter_GetFolderItem(type);
	GSList *list;
	int index;

	if (item == NULL)
		return -1;
	list = Inter_GetUserData(item);
	for (index = 0; list != NULL; index++) {
		if (((MsgInfo *)list->data)->msgnum == number)
			return index;
		list = list->next;
	}
	return -1;
}
