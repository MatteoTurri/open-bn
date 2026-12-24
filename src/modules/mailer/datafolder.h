/*
 * CDataFolder: the mail folders and their messages, on the folders of libscemail. A message is named by its index, the
 * line in the sorted list of its folder, or by its number, the name of its file.
 */

#ifndef MAILER_DATAFOLDER_H
#define MAILER_DATAFOLDER_H

#pragma interface

#include "bool.h"
#include "syncobj.h"

extern "C" {
#include "folder.h"
#include "procmime.h"
#include "procmsg.h"
}

/* The directory of the mailbox, in the home directory, and those of the folders in it. */
#define MAILBOX_DIR        "Mail"
#define FOLDER_NAME_INBOX  "inbox"
#define FOLDER_NAME_OUTBOX "outbox"
#define FOLDER_NAME_DRAFT  "draft"
#define FOLDER_NAME_QUEUE  "queue"
#define FOLDER_NAME_TRASH  "trash"

enum eFOLDER_ITEM_TYPE {
	FOLDER_ITEM_INBOX = 0,
	FOLDER_ITEM_OUTBOX = 1, /* sent mail */
	FOLDER_ITEM_DRAFT = 2,
	FOLDER_ITEM_QUEUE = 3, /* mail waiting to be sent */
	FOLDER_ITEM_TRASH = 4
};

/* Returns the result of call, or failed if another thread is using the folders. */
#define LOCKED_CALL(type, failed, call) \
	type result = failed; \
	if (m_mutex.TryLock() == SYNC_OK) { \
		result = call; \
		m_mutex.UnLock(); \
	} \
	return result

/*
 * Each public function calls its Inter_ function with the folders locked. In the parameters, update is whether to read
 * the list of the messages again, write whether to write then the cache and the marks of the folder.
 */
class CDataFolder {
public:
	CDataFolder();
	virtual ~CDataFolder();

	/* These return the number of the message in its new folder, -1 on error, 0 if the folders are in use. */
	int AddMsgFile(eFOLDER_ITEM_TYPE type, char *file, BOOL remove_source, BOOL write, BOOL update)
	{
		LOCKED_CALL(int, 0, Inter_AddMsgFile(type, file, remove_source, write, update));
	}

	int CopyMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index)
	{
		LOCKED_CALL(int, 0, Inter_CopyMsg(dest, src, index));
	}

	int MoveMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index)
	{
		LOCKED_CALL(int, 0, Inter_MoveMsg(dest, src, index));
	}

	int MoveMsgQueue2Out(int number, BOOL write, BOOL update)
	{
		LOCKED_CALL(int, 0, Inter_MoveMsgQueue2Out(number, write, update));
	}

	BOOL SetMsgFlagUnread(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_SetMsgFlag(type, index, TRUE, MSG_UNREAD));
	}

	BOOL SetMsgFlagRead(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_SetMsgFlag(type, index, FALSE, MSG_UNREAD));
	}

	BOOL SetMsgFlagLock(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_SetMsgFlag(type, index, TRUE, MSG_LOCKED));
	}

	BOOL SetMsgFlagUnlock(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_SetMsgFlag(type, index, FALSE, MSG_LOCKED));
	}

	BOOL RemoveMsg(eFOLDER_ITEM_TYPE type, int index) { LOCKED_CALL(BOOL, FALSE, Inter_RemoveMsg(type, index)); }

	BOOL RemoveAllMsg(eFOLDER_ITEM_TYPE type) { LOCKED_CALL(BOOL, FALSE, Inter_RemoveAllMsg(type)); }

	BOOL SetSort(FolderSortKey key, FolderSortType order) { LOCKED_CALL(BOOL, FALSE, Inter_SetSort(key, order)); }

	BOOL SetSort(eFOLDER_ITEM_TYPE type, FolderSortKey key, FolderSortType order)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_SetSort(type, key, order));
	}

	int WriteCache(eFOLDER_ITEM_TYPE type) { LOCKED_CALL(int, -1, Inter_WriteCache(type)); }

	int WriteMark(eFOLDER_ITEM_TYPE type) { LOCKED_CALL(int, -1, Inter_WriteMark(type)); }

	int GetMsgMax(eFOLDER_ITEM_TYPE type) { LOCKED_CALL(int, 0, Inter_GetMsgMax(type)); }

	int GetMsgUnreadNum(eFOLDER_ITEM_TYPE type) { LOCKED_CALL(int, 0, Inter_GetMsgUnreadNum(type)); }

	BOOL GetMsgNumber(eFOLDER_ITEM_TYPE type, int *numbers, int max)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgNumber(type, numbers, max));
	}

	/* These write in buf a header of a message, cut to size bytes; GetMsgTimeStamp writes nothing. */
	BOOL GetMsgDate(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgDate(type, index, buf, size));
	}

	BOOL GetMsgTimeStamp(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgTimeStamp(type, index, buf, size));
	}

	BOOL GetMsgTo(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgTo(type, index, buf, size));
	}

	BOOL GetMsgCc(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetHeaderField(type, "Cc:", index, buf, size));
	}

	BOOL GetMsgBcc(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetHeaderField(type, "Bcc:", index, buf, size));
	}

	BOOL GetMsgReplyTo(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetHeaderField(type, "Reply-To:", index, buf, size));
	}

	BOOL GetMsgFrom(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgFrom(type, index, buf, size));
	}

	BOOL GetMsgXMailer(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetHeaderField(type, "X-Mailer:", index, buf, size));
	}

	BOOL GetMsgSubject(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgSubject(type, index, buf, size));
	}

	BOOL GetMsgText(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgText(type, index, buf, size));
	}

	int GetMsgTextSize(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(int, -1, Inter_GetMsgTextSize(type, index));
	}

	BOOL GetMsgPath(eFOLDER_ITEM_TYPE type, int index, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgPath(type, index, buf, size));
	}

	BOOL GetMsgPathFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, char *buf, int size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgPathFromMsgNumber(type, number, buf, size));
	}

	BOOL GetMsgSize(eFOLDER_ITEM_TYPE type, int index, int *size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgSize(type, index, size));
	}

	BOOL GetMsgSizeFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, int *size)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgSizeFromMsgNumber(type, number, size));
	}

	MsgInfo *GetMsgInfo(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(MsgInfo *, NULL, Inter_GetMsgInfo(type, index));
	}

	BOOL UpdateHeaderList(eFOLDER_ITEM_TYPE type, BOOL write)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_UpdateHeaderList(type, write, TRUE));
	}

	BOOL GetMimeInfo(eFOLDER_ITEM_TYPE type, int index, MimeInfo *&mime)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMimeInfo(type, index, mime));
	}

	int GetLineFromMsgNumber(eFOLDER_ITEM_TYPE type, int number)
	{
		LOCKED_CALL(int, -1, Inter_GetLineFromMsgNumber(type, number));
	}

	BOOL GetMsgFlagUnread(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgFlag(type, index, MSG_UNREAD));
	}

	BOOL GetMsgFlagLock(eFOLDER_ITEM_TYPE type, int index)
	{
		LOCKED_CALL(BOOL, FALSE, Inter_GetMsgFlag(type, index, MSG_LOCKED));
	}

	FolderSortKey GetSortKey(eFOLDER_ITEM_TYPE type)
	{
		FolderSortKey key; /* NOTE: bug: not set if the folders are in use */

		if (m_mutex.TryLock() == SYNC_OK) {
			key = Inter_GetSortKey(type);
			m_mutex.UnLock();
		}
		return key;
	}

	FolderSortType GetSortOrder(eFOLDER_ITEM_TYPE type)
	{
		FolderSortType order; /* NOTE: bug: not set if the folders are in use */

		if (m_mutex.TryLock() == SYNC_OK) {
			order = Inter_GetSortOrder(type);
			m_mutex.UnLock();
		}
		return order;
	}

	int GetErrNo() { return m_errno; }

private:
	BOOL Inter_Init();
	void Inter_Delete();
	BOOL Inter_CreateFolder(const char *name, const char *path);
	void Inter_DeleteFolder();
	FolderItem *Inter_CreateFolderItem(FolderItem *parent, SpecialFolderItemType stype, const char *name,
	    const char *path);
	BOOL Inter_UpdateHeaderList(eFOLDER_ITEM_TYPE type, BOOL write, BOOL rescan);
	void Inter_DeleteMsgInfo(MsgInfo *info);
	GSList *Inter_GetUserData(FolderItem *item);
	MsgInfo *Inter_GetMsgInfo(eFOLDER_ITEM_TYPE type, int index);
	int Inter_AddMsgFile(eFOLDER_ITEM_TYPE type, char *file, BOOL remove_source, BOOL write, BOOL update);
	int Inter_CopyMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index);
	int Inter_MoveMsg(eFOLDER_ITEM_TYPE dest, eFOLDER_ITEM_TYPE src, int index);
	int Inter_MoveMsgQueue2Out(int number, BOOL write, BOOL update);
	BOOL Inter_RemoveMsg(eFOLDER_ITEM_TYPE type, int index);
	BOOL Inter_RemoveAllMsg(eFOLDER_ITEM_TYPE type);
	int Inter_WriteCache(eFOLDER_ITEM_TYPE type);
	int Inter_WriteMark(eFOLDER_ITEM_TYPE type);
	FolderItem *Inter_GetFolderItem(eFOLDER_ITEM_TYPE type);
	int Inter_GetMsgMax(eFOLDER_ITEM_TYPE type);
	int Inter_GetMsgUnreadNum(eFOLDER_ITEM_TYPE type);
	BOOL Inter_GetMsgNumber(eFOLDER_ITEM_TYPE type, int *numbers, int max);
	BOOL Inter_GetMsgDate(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetMsgTimeStamp(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetMsgTo(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetHeaderField(eFOLDER_ITEM_TYPE type, char *name, int index, char *buf, int size);
	void GetMsgFlags(FolderItem *item, MsgFlags *flags, int index);
	BOOL Inter_GetMsgFlag(eFOLDER_ITEM_TYPE type, int index, MsgPermFlags flag);
	BOOL Inter_SetMsgFlag(eFOLDER_ITEM_TYPE type, int index, BOOL set, MsgPermFlags flag);
	BOOL Inter_SetSort(eFOLDER_ITEM_TYPE type, FolderSortKey key, FolderSortType order);
	FolderSortKey Inter_GetSortKey(eFOLDER_ITEM_TYPE type);
	FolderSortType Inter_GetSortOrder(eFOLDER_ITEM_TYPE type);
	BOOL Inter_SetSort(FolderSortKey key, FolderSortType order);
	BOOL Inter_GetMsgFrom(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetMsgSubject(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetMsgText(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	int Inter_GetMsgTextSize(eFOLDER_ITEM_TYPE type, int index);
	BOOL Inter_GetMsgPath(eFOLDER_ITEM_TYPE type, int index, char *buf, int size);
	BOOL Inter_GetMsgPathFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, char *buf, int size);
	BOOL Inter_GetMsgSize(eFOLDER_ITEM_TYPE type, int index, int *size);
	BOOL Inter_GetMsgSizeFromMsgNumber(eFOLDER_ITEM_TYPE type, int number, int *size);
	BOOL Inter_GetMimeInfo(eFOLDER_ITEM_TYPE type, int index, MimeInfo *&mime);
	int Inter_GetLineFromMsgNumber(eFOLDER_ITEM_TYPE type, int number);

	/* 0x00 */ Folder *m_folder; /* the mailbox: the parent of the five folders */
	/* 0x04 */ CMutexObj m_mutex;
	/*
	 * The errno of the last write or move that failed.
	 * NOTE: bug: never reset, so a later failure of another kind gives it again
	 */
	/* 0x20 */ int m_errno;
}; /* size = 0x28, with the pointer to the virtual functions at 0x24 */

#undef LOCKED_CALL

#endif
