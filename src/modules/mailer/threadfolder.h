/*
 * CThreadFolder: the thread that works on the folders. It runs one command at a time; GetResult gives its result.
 */

#ifndef MAILER_THREADFOLDER_H
#define MAILER_THREADFOLDER_H

#include <string>
#include "datafolder.h"
#include "threadbase.h"

/* The result of the commands that only succeed or fail, which can also be ENOSPC. */
enum {
	RESULT_OK = 0,
	RESULT_ERROR = 1
};

/* The bytes of a UTF-8 character after the first one are 10xxxxxx. */
#define IS_UTF8_TRAIL(c) (((c) & 0xC0) == 0x80)

class CThreadFolder : public CThreadBase {
public:
	CThreadFolder();
	virtual ~CThreadFolder();
	virtual BOOL MainLoop();

	/* These start a command, and return FALSE if another one has not finished. The pointers are written later. */
	BOOL RemoveMsg(eFOLDER_ITEM_TYPE type, int index);
	BOOL AddFolder(eFOLDER_ITEM_TYPE type, char *file, int *error);
	BOOL SetSort(eFOLDER_ITEM_TYPE type, FolderSortKey key, FolderSortType order, int *index);
	BOOL UpdateList(eFOLDER_ITEM_TYPE type);
	BOOL GetMailbody(eFOLDER_ITEM_TYPE type, int index, int *dest, int size, char *text, char *work, int text_size,
	    char *quote_mark, char *head, char *tail);

	BOOL GetResult(int *result);
	BOOL IsBusy();
	virtual eTHREAD_TYPE GetThreadTypeSelf() const;

private:
	enum eCOMMAND {
		COMMAND_NONE = 0,
		COMMAND_REMOVE_MSG = 1,
		COMMAND_UPDATE_LIST = 2,
		COMMAND_ADD_FOLDER = 3,
		COMMAND_SET_SORT = 4,
		COMMAND_GET_MAILBODY = 5
	};

	char *l_RoundString(char *text, int size, int &cut);
	int l_GetQuoteText(char *text, char *quote_mark, char *head, char *tail, int size, int unused);
	void l_ComRemoveMsg();
	void l_ComAddFolder();
	void l_ComSetSort();
	void l_ComUpdateList();
	void l_ComGetMailbody();

	/* 0x08 */ BOOL m_busy; /* always TRUE: m_command tells whether there is work */
	/* 0x0C */ eCOMMAND m_command;

	/* The arguments of the command */
	/* 0x10 */ eFOLDER_ITEM_TYPE m_type;
	/* 0x14 */ int m_index;
	/* 0x18 */ FolderSortKey m_sortKey;
	/* 0x1C */ FolderSortType m_sortOrder;
	/* 0x20 */ int *m_sortIndex;
	/* 0x24 */ string m_file;
	/* 0x28 */ int *m_addError;
	/* 0x2C */ int *m_dest;
	/* 0x30 */ int m_size;
	/* 0x34 */ char *m_text;
	/* 0x38 */ char *m_work;
	/* 0x3C */ int m_textSize;
	/* 0x40 */ char *m_quoteMark;
	/* 0x44 */ char *m_head;
	/* 0x48 */ char *m_tail;

	/* 0x4C */ int m_result;
}; /* size = 0x50 */

#endif
