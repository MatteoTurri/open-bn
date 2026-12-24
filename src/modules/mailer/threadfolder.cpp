/*
 * CThreadFolder: the commands on the folders. The public functions store the arguments of a command, and the thread
 * runs it (the l_Com functions) in MainLoop.
 */

#include "threadfolder.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "amx.h"
#include "data.h"
#include "pfs.h"

extern "C" {
#include "utils.h"
}

/* Cuts a UTF-8 text between two characters so that it fits in size bytes; sets cut to whether it did not fit. */
char *CThreadFolder::l_RoundString(char *text, int size, int &cut)
{
	if (strlen(text) >= size) {
		char *end = &text[size - 1];

		while (IS_UTF8_TRAIL(*end))
			end--;
		*end = '\0';
		cut = TRUE;
	} else {
		cut = FALSE;
	}
	return text;
}

/*
 * Replaces text with head, its lines with quote_mark before each one, and tail. Returns whether some lines have been
 * left out because they did not fit in size bytes, or -1 on error.
 */
int CThreadFolder::l_GetQuoteText(char *text, char *quote_mark, char *head, char *tail, int size, int unused)
{
	GSList *lines = NULL;
	BOOL cut = FALSE;

	if (text == NULL || quote_mark == NULL)
		return -1;
	if (strlen(head) + strlen(head) > size) /* NOTE: bug: head is counted twice and tail never */
		return -1;

	char *copy = s_strdup(text);

	if (copy == NULL)
		return -1;

	char *line = copy;

	while (line != NULL && *line != '\0') {
		char *next;
		char *end = strchr(line, '\n');

		if (end != NULL) {
			*end = '\0';
			next = end + 1;
		} else {
			next = NULL;
		}

		GSList *list = s_slist_append(lines, s_strdup(line));

		if (list == NULL)
			break;
		lines = list;
		if (next - copy > size)
			break;
		line = next;
	}
	s_free(copy);

	GSList *item = lines;

	strcpy(text, head);

	int len = strlen(text);

	while (TRUE) {
		if (item != NULL) {
			int line_len = strlen((char *)item->data) + strlen(quote_mark) + 1; /* with the '\n' */
			int new_len = len + line_len;

			if (new_len + strlen(tail) < size) {
				char *quoted = new char[line_len + 2];

				sprintf(quoted, "%s%s\n", quote_mark, (char *)item->data);
				strcat(text, quoted);
				delete[] quoted;
				len = new_len;
				item = item->next;
			} else {
				cut = TRUE;
				break;
			}
		} else {
			break;
		}
	}
	strcat(text, tail);
	if (lines != NULL)
		slist_free_strings(lines); /* NOTE: bug: the nodes of the list are not freed */
	return cut;
}

CThreadFolder::CThreadFolder()
{
	m_busy = TRUE;
	m_command = COMMAND_NONE;
}

CThreadFolder::~CThreadFolder()
{}

BOOL CThreadFolder::MainLoop()
{
	if (m_busy) {
		switch (m_command) {
		case COMMAND_NONE:
			break;
		case COMMAND_REMOVE_MSG:
			l_ComRemoveMsg();
			m_command = COMMAND_NONE;
			break;
		case COMMAND_UPDATE_LIST:
			l_ComUpdateList();
			m_command = COMMAND_NONE;
			break;
		case COMMAND_ADD_FOLDER:
			l_ComAddFolder();
			m_command = COMMAND_NONE;
			break;
		case COMMAND_SET_SORT:
			l_ComSetSort();
			m_command = COMMAND_NONE;
			break;
		case COMMAND_GET_MAILBODY:
			l_ComGetMailbody();
			m_command = COMMAND_NONE;
			break;
		}
	}
	return TRUE;
}

BOOL CThreadFolder::RemoveMsg(eFOLDER_ITEM_TYPE type, int index)
{
	if (m_command == COMMAND_NONE) {
		m_type = type;
		m_index = index;
		m_result = RESULT_OK;
		m_command = COMMAND_REMOVE_MSG;
		return TRUE;
	}
	return FALSE;
}

void CThreadFolder::l_ComRemoveMsg()
{
	m_result = RESULT_OK;

	CDataFolder *folder = GetDataFolder();

	if (folder == NULL) {
		m_result = RESULT_ERROR;
		return;
	}
	if (folder->RemoveMsg(m_type, m_index) != TRUE) {
		if (folder->GetErrNo() == ENOSPC)
			m_result = ENOSPC;
		else
			m_result = RESULT_ERROR;
	}
	PfsSync();
}

/*
 * Adds the message of a file, which is then removed. The result is the index of the message, -1 on error, with the
 * errno in *error.
 */
BOOL CThreadFolder::AddFolder(eFOLDER_ITEM_TYPE type, char *file, int *error)
{
	if (m_command == COMMAND_NONE) {
		m_type = type;
		m_addError = error;
		m_file = file;
		m_result = RESULT_OK;
		m_command = COMMAND_ADD_FOLDER;
		return TRUE;
	}
	return FALSE;
}

void CThreadFolder::l_ComAddFolder()
{
	m_result = -1;

	CDataFolder *folder = GetDataFolder();

	if (folder == NULL)
		return;
	if (m_type >= FOLDER_ITEM_INBOX) {
		int number = folder->AddMsgFile(m_type, (char *)m_file.c_str(), TRUE, TRUE, TRUE);

		if (number < 0) {
			if (m_addError != NULL)
				*m_addError = errno;
		}
		m_result = folder->GetLineFromMsgNumber(m_type, number);
	}
	PfsSync();
}

/* Sorts a folder. index can be NULL; *index is a message, and is updated to its place in the new order. */
BOOL CThreadFolder::SetSort(eFOLDER_ITEM_TYPE type, FolderSortKey key, FolderSortType order, int *index)
{
	if (m_command == COMMAND_NONE) {
		m_type = type;
		m_sortKey = key;
		m_sortOrder = order;
		m_sortIndex = index;
		m_result = RESULT_OK;
		m_command = COMMAND_SET_SORT;
		return TRUE;
	}
	return FALSE;
}

void CThreadFolder::l_ComSetSort()
{
	int number = -1;

	m_result = RESULT_OK;

	CDataFolder *folder = GetDataFolder();

	if (folder == NULL) {
		m_result = RESULT_ERROR;
		return;
	}
	if (m_sortIndex != NULL) {
		MsgInfo *info = folder->GetMsgInfo(m_type, *m_sortIndex);

		if (info != NULL) {
			number = info->msgnum;
			procmsg_msginfo_free(info);
		}
	}
	if (folder->SetSort(m_type, m_sortKey, m_sortOrder) == TRUE) {
		if (m_sortIndex != NULL && number >= 0)
			*m_sortIndex = folder->GetLineFromMsgNumber(m_type, number);
	} else {
		if (folder->GetErrNo() == ENOSPC)
			m_result = ENOSPC;
		else
			m_result = RESULT_ERROR;
	}
	PfsSync();
}

BOOL CThreadFolder::UpdateList(eFOLDER_ITEM_TYPE type)
{
	if (m_command == COMMAND_NONE) {
		m_type = type;
		m_result = RESULT_OK;
		m_command = COMMAND_UPDATE_LIST;
		return TRUE;
	}
	return FALSE;
}

/* Getting a message reads the list of its folder if it is not in memory. */
void CThreadFolder::l_ComUpdateList()
{
	CDataFolder *folder = GetDataFolder();

	if (folder == NULL) {
		m_result = RESULT_ERROR;
		return;
	}

	MsgInfo *info = folder->GetMsgInfo(m_type, 0);

	if (info != NULL)
		procmsg_msginfo_free(info);
	m_result = RESULT_OK;
}

/*
 * Writes in dest, a string of the script of size bytes, the text of a message with head, quote_mark and tail as in
 * l_GetQuoteText; if type or index is negative, the text already in text. work is a buffer of size bytes, text one of
 * text_size bytes. The result is whether the text has been cut, -1 on error.
 */
BOOL CThreadFolder::GetMailbody(eFOLDER_ITEM_TYPE type, int index, int *dest, int size, char *text, char *work,
    int text_size, char *quote_mark, char *head, char *tail)
{
	if (m_command == COMMAND_NONE) {
		m_type = type;
		m_index = index;
		m_dest = dest;
		m_size = size;
		m_text = text;
		m_work = work;
		m_textSize = text_size;
		m_quoteMark = quote_mark;
		m_head = head;
		m_tail = tail;
		m_result = RESULT_OK;
		m_command = COMMAND_GET_MAILBODY;
		return TRUE;
	}
	return FALSE;
}

void CThreadFolder::l_ComGetMailbody()
{
	CDataFolder *folder = GetDataFolder();

	if (folder == NULL) {
		m_result = -1;
		return;
	}
	memset(m_dest, 0, m_size);
	memset(m_work, 0, m_size);
	if (m_type >= FOLDER_ITEM_INBOX && m_index >= 0) {
		memset(m_text, 0, m_size);
		if (folder->GetMsgText(m_type, m_index, m_text, m_textSize) != TRUE) {
			m_result = -1;
			return;
		}
		m_text[m_textSize - 1] = '\0';
	}
	if (strlen(m_quoteMark) != 0) {
		m_result = l_GetQuoteText(m_text, m_quoteMark, m_head, m_tail, m_size, -1);
		amx_SetString((cell *)m_dest, m_text, 1);
	} else {
		int head_len = strlen(m_head);
		int tail_len = strlen(m_tail);

		if (head_len > 0 || tail_len > 0) {
			l_RoundString(m_text, m_size - head_len - tail_len - 1, m_result);
			sprintf(m_work, "%s%s\n%s", m_head, m_text, m_tail);
			amx_SetString((cell *)m_dest, m_work, 1);
		} else {
			l_RoundString(m_text, m_size, m_result);
			amx_SetString((cell *)m_dest, m_text, 1);
		}
	}
}

/* Gives the result of the last command; returns FALSE if it has not finished. */
BOOL CThreadFolder::GetResult(int *result)
{
	if (m_command != COMMAND_NONE)
		return FALSE;
	*result = m_result;
	return TRUE;
}

BOOL CThreadFolder::IsBusy()
{
	return m_busy;
}

eTHREAD_TYPE CThreadFolder::GetThreadTypeSelf() const
{
	return THREAD_FOLDER;
}
