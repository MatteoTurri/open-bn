/*
 * The mailer module (/opt0/bn/modules/mailer.so): the Small natives "mx_*", which give the scripts of the mailer the
 * folders, the messages, the address book and the settings. A message is named by its folder (FOLDER_ITEM_*) and its
 * index, the line in the sorted list of the folder.
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "amx.h"
#include "app/biff.h"
#include "app/bnapi.h"
#include "app/jobinit2.h"
#include "fs/bbfile_dir.h"
#include "ime/conkbd.h"
#include "lib/ccc.h"
#include "addrbook.h"
#include "amxmngr.h"
#include "data.h"
#include "pfs.h"
#include "thread.h"
#include "threadfolder.h"
#include "threadrecv.h"
#include "threadsend.h"

extern "C" {
#include "codeconv.h"
#include "compose.h"
#include "pfsfile.h"
#include "procheader.h"
#include "scemail.h"
#include "utils.h"
}

#define MAIL_URI     HOME_URI "/" MAILBOX_DIR
#define TMP_FILE_URI MAIL_URI "/tmp.dat" /* a message being written */

/* The space of the partition that is always left free: what the system keeps and what the mailer adds. */
#define SYSTEM_MARGIN (128 * 1024 * 1024)
#define MAILER_MARGIN (384 * 1024)

#define TEXT_SIZE        0x80000
#define HEADER_SIZE      0x2000
#define QUOTE_SIZE       1024 /* the lines before and after a quoted text */
#define QUOTE_MARK_SIZE  64
#define PREF_NAME_SIZE   64
#define PREF_TEXT_SIZE   1024
#define DATE_FORMAT_SIZE 64
#define ADDR_TEXT_SIZE   256 /* "name <address>" */
#define XMAILER_SIZE     64   /* compose_set_xmailer takes 63 characters at most */

/* The parameters of BNAPI::GetSystemParam and BNAPI::GetSystemParamStr. */
enum {
	SYS_NETWORK_UP = 301,
	SYS_TIME_ZONE = 714,   /* in minutes */
	SYS_SUMMER_TIME = 716, /* 1 if it is in use */
	SYS_TIME_NOTATION = 717,
	SYS_DATE_NOTATION = 718,
	SYS_STR_VERSION = 900
};

/* The values of SYS_DATE_NOTATION. */
enum {
	DATE_NOTATION_YMD = 0,
	DATE_NOTATION_MDY = 1,
	DATE_NOTATION_DMY = 2
};

/* The values of SYS_TIME_NOTATION. */
enum {
	TIME_NOTATION_24H = 0,
	TIME_NOTATION_12H = 1
};

/* The result of l_CheckAccountRecv and l_CheckAccountSend. */
enum {
	ACCOUNT_READY = 0,
	ACCOUNT_NONE = 1,      /* it has not been set up */
	ACCOUNT_INCOMPLETE = 2 /* a setting is missing */
};

/* The flags of l_FormatAddressList. */
enum {
	ADDRESS_UNFOLD = 1 << 0, /* join the lines of the header */
	ADDRESS_NEWLINE = 1 << 1 /* one address for each line */
};

/* What mx_GetMsgSubject removes from the start of the subject. */
enum {
	STRIP_NONE = 0,
	STRIP_REPLY = 1,
	STRIP_FORWARD = 2
};

/* The states of mx_SetMsgStatus. */
enum {
	STATUS_READ = 0,
	STATUS_UNREAD = 1,
	STATUS_LOCK = 2,
	STATUS_UNLOCK = 3
};

/* The result of mx_CheckToCcBcc. */
enum {
	ADDRESSED_TO = 0,
	ADDRESSED_CC = 1,
	ADDRESSED_BCC = 2 /* in neither of the two headers */
};

/* The result of mx_SetAddr. */
enum {
	SET_ADDR_OK = 0,
	SET_ADDR_ARGUMENT = 1, /* an argument is missing */
	SET_ADDR_TOO_LONG = 2
};

/* The modes of mx_SetMsgBlock and mx_SetMsgStart. The first three are those of ComposeMode. */
enum {
	WRITE_NEW = 0,
	WRITE_REPLY = 1,
	WRITE_FORWARD = 2,
	WRITE_REWRITE = 4,  /* a message of the folders, edited again */
	WRITE_FROM_ARGS = 5 /* the text comes from the arguments of the mailer page */
};

static BOOL s_bTerminate = FALSE;
static BOOL s_bInit = FALSE;
static BOOL s_bRestartBiff = FALSE; /* a setting of the check for new mail has changed */

/* The work buffers of the natives. */
static char s_szText[TEXT_SIZE];
static char s_szBody[TEXT_SIZE];
static char s_szTo[HEADER_SIZE];
static char s_szCc[HEADER_SIZE];
static char s_szBcc[HEADER_SIZE];
static char s_szSubject[HEADER_SIZE];

/* The quote arguments of the last mx_GetMsgBodyStart, which the thread reads. */
static char s_szHead[QUOTE_SIZE];
static char s_szTail[QUOTE_SIZE];
static char s_szQuoteMark[QUOTE_MARK_SIZE];

static BOOL l_Exit();

static inline PrefsCommon *l_GetCommon()
{
	return GetConfig() != NULL ? GetConfig()->GetCommon() : NULL;
}

/* Creates the directories, and starts libscemail and the threads. Returns FALSE on error. */
static BOOL l_Init()
{
	char xmailer[XMAILER_SIZE];
	string version;

	PfsMakeDir(PARTITION_URI "/contents/mailer", 0777);
	PfsMakeDir(HOME_URI, 0777);
	PfsMakeDir(MAIL_URI, 0777);
	PfsMakeDir(MAIL_URI "/" FOLDER_NAME_INBOX, 0777);
	PfsMakeDir(MAIL_URI "/" FOLDER_NAME_OUTBOX, 0777);
	PfsMakeDir(MAIL_URI "/" FOLDER_NAME_DRAFT, 0777);
	PfsMakeDir(MAIL_URI "/" FOLDER_NAME_QUEUE, 0777);
	PfsMakeDir(MAIL_URI "/" FOLDER_NAME_TRASH, 0777);
	if (PfsGetPrefix() != NULL) {
		char home[PATH_SIZE];

		set_dir_prefix(PfsGetPrefix());
		sprintf(home, "%s%s", PfsGetPrefix(), HOME_DIR);
		set_home_dir(home);
		pfs_set_patmargin(SYSTEM_MARGIN + MAILER_MARGIN);
		if (scemail_init() == 0 && DataCreate() == TRUE && ThreadCreate() == TRUE) {
			scemail_set_timezone(
			    BNAPI::GetSystemParam(SYS_TIME_ZONE) + BNAPI::GetSystemParam(SYS_SUMMER_TIME) * 60);
			version = BNAPI::GetSystemParamStr(SYS_STR_VERSION);
			sprintf(xmailer, "%s%s", "\"PlayStation BB Navigator\" Version ", version.c_str());
			compose_set_xmailer(xmailer);
			Biff::SetSyncNavi(0);
			myUsbKeyboard_Init(gBindKeytableForMailer);
			PfsSync();
			s_bInit = TRUE;
			return TRUE;
		}
	}
	l_Exit();
	PfsSync();
	s_bInit = FALSE;
	return FALSE;
}

/* Ends what l_Init started. Returns TRUE. */
static BOOL l_Exit()
{
	ThreadDestroy();
	DataDestroy();
	close_log_file();
	PfsSync();
	PfsUnMount();
	Biff::SetSyncNavi(1);
	myUsbKeyboard_Init(gBindKeytableDefault);
	return TRUE;
}

/* Not called. */
static void l_Dummy()
{}

/* Ends the program if s_bTerminate is set. Not called. */
static void l_CheckTerminate()
{
	if (s_bTerminate == TRUE) {
		s_bTerminate = FALSE;
		l_Exit();
		exit(1);
	}
}

/* Entry points that bn resolves by name after dlopen (app/module.cpp). */
extern "C" void Init()
{}

extern "C" void Exit()
{
	l_Exit();
}

/*
 * Returns a copy of a list of addresses (ADDRESS_* flags), or NULL. *cut is set if it does not fit in size bytes: only
 * the addresses that fit whole are copied.
 */
static char *l_FormatAddressList(char *text, int size, int *cut, int flags)
{
	char *list;
	char *p;
	char *comma;

	if (text == NULL)
		return NULL;
	list = s_strndup(text, size - 1);
	if (list == NULL)
		return NULL;
	if (strlen(text) < size) {
		*cut = 0;
	} else {
		*cut = 1;
		p = list;
		while (p != NULL && *p != '\0') {
			comma = strchr_with_skip_quote(p, '"', ',');
			if (comma != NULL) {
				p = comma + 1;
			} else {
				if (p == list) {
					if (text[size - 1] != ',')
						*list = '\0';
				} else {
					p[-1] = '\0';
				}
				p = NULL;
			}
		}
	}
	if (flags & ADDRESS_UNFOLD)
		unfold_line(list);
	if (flags & ADDRESS_NEWLINE)
		subst_char(list, ',', '\n'); /* NOTE: bug: also the commas inside quotes */
	return list;
}

/* Cuts a UTF-8 text between two characters so that it fits in size bytes, and sets *cut if it did not fit. */
static char *l_CutText(char *text, int size, int *cut)
{
	if (strlen(text) >= size) {
		char *p = &text[size - 1];

		while (IS_UTF8_TRAIL(*p))
			p--;
		*p = '\0';
		*cut = 1;
	} else {
		*cut = 0;
	}
	return text;
}

/*
 * Replaces text with head, its lines with quote_mark before each one, and tail. Returns 1 if some lines have been left
 * out because they did not fit in size bytes, 0 if not, -1 on error.
 */
static int l_QuoteText(char *text, char *quote_mark, char *head, char *tail, int size, int unused)
{
	GSList *lines = NULL;
	GSList *item;
	int cut = 0;
	int len;
	char *copy;
	char *line;
	char *next;
	char *end;
	GSList *list;

	if (text == NULL || quote_mark == NULL)
		return -1;
	if (strlen(head) + strlen(head) > size) /* NOTE: bug: head is counted twice and tail never */
		return -1;
	copy = s_strdup(text);
	if (copy == NULL)
		return -1;
	line = copy;
	while (line != NULL && *line != '\0') {
		end = strchr(line, '\n');
		if (end != NULL) {
			*end = '\0';
			next = end + 1;
		} else {
			next = NULL;
		}
		list = s_slist_append(lines, s_strdup(line));
		if (list == NULL)
			break;
		lines = list;
		if (next - copy > size)
			break;
		line = next;
	}
	s_free(copy);
	item = lines;
	strcpy(text, head);
	len = strlen(text);
	while (TRUE) {
		if (item == NULL)
			goto end;

		int line_len = strlen((char *)item->data) + strlen(quote_mark) + 1; /* with the '\n' */

		if (len + line_len + strlen(tail) < size) {
			char *quoted = new char[line_len + 2];

			sprintf(quoted, "%s%s\n", quote_mark, (char *)item->data);
			strcat(text, quoted);
			delete[] quoted;
			len += line_len;
		} else {
			break;
		}
		item = item->next;
	}
	cut = 1;
end:
	strcat(text, tail);
	if (lines != NULL)
		slist_free_strings(lines); /* NOTE: bug: the nodes of the list are not freed */
	return cut;
}

/* Returns a copy of a UTF-8 text; if it is longer than size bytes, only the characters that fit, and "...". */
char *l_TrimString(const char *text, int size)
{
	const char *p = text;
	int len = 0;
	int char_len;
	char *copy;
	char *result;

	if (text == NULL)
		return NULL;
	if (strlen(text) <= size)
		return s_strdup(text);
	while (*p != '\0') {
		char_len = conv_utf8_mblen(p, MB_LEN_MAX);
		if (char_len == 0)
			break;
		if (char_len < 0)
			return s_strdup(text);
		if (len + char_len > size)
			break;
		len += char_len;
		p += char_len;
	}
	copy = s_strndup(text, len);
	result = s_strconcat(copy, "...", NULL);
	s_free(copy);
	return result;
}

/* Returns the size in bytes of the first count characters of a UTF-8 text. */
int l_CountByte(char *text, int count)
{
	const unsigned char *p = (const unsigned char *)text;

	for (int i = 0; i < count; i++)
		sceCccDecodeUTF8(&p);
	return (char *)p - text;
}

/* Returns whether the account can receive mail (ACCOUNT_*). */
int l_CheckAccountRecv()
{
	PrefsAccount *account = l_GetAccount();

	if (account == NULL)
		return ACCOUNT_NONE;
	if (GetConfig()->IsNewAccount())
		return ACCOUNT_NONE;
	if (account->userid == NULL || account->passwd == NULL || account->recv_server == NULL)
		return ACCOUNT_INCOMPLETE;
	return ACCOUNT_READY;
}

/* Returns whether the account can send mail (ACCOUNT_*). */
int l_CheckAccountSend()
{
	PrefsAccount *account = l_GetAccount();

	if (account == NULL)
		return ACCOUNT_NONE;
	if (GetConfig()->IsNewAccount())
		return ACCOUNT_NONE;
	if (account->smtp_server == NULL || account->address == NULL)
		return ACCOUNT_INCOMPLETE;
	if (account->pop_before_smtp != TRUE)
		return ACCOUNT_READY;
	return l_CheckAccountRecv();
}

/* Removes the spaces around the text, then a "Re:" and the spaces after it. */
void l_TrimRe(char *text)
{
	char *p; /* NOTE: bug: not set if there is no prefix */

	g_strstrip(text);
	if (strncasecmp(text, "Re: ", 3) == 0)
		p = text + 3;
	while (isspace(*p))
		p++;
	memmove(text, p, strlen(p) + 1);
}

/* Removes the spaces around the text, then a "Fw:" or a "Fwd:" and the spaces after it. */
void l_TrimFw(char *text)
{
	char *p; /* NOTE: bug: not set if there is no prefix */

	g_strstrip(text);
	if (strncasecmp(text, "Fw: ", 3) == 0)
		p = text + 3;
	else if (strncasecmp(text, "Fwd: ", 4) == 0)
		p = text + 4;
	while (isspace(*p))
		p++;
	memmove(text, p, strlen(p) + 1);
}

/* mlModuleCall(): does nothing; returns 1. */
static cell AMX_NATIVE_CALL n_mlModuleCall(AMX *amx, cell *params)
{
	return 1;
}

/* mx_Init(): starts the mailer, if it has not started yet; returns 1. */
static cell AMX_NATIVE_CALL n_mx_Init(AMX *amx, cell *params)
{
	if (s_bInit == TRUE)
		return 1;
	l_Init();
	return 1;
}

/* mx_RemoveMsgBlock(folder, index): returns RESULT_OK, RESULT_ERROR or ENOSPC. */
static cell AMX_NATIVE_CALL n_mx_RemoveMsgBlock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	int result = RESULT_OK;

	if (folder == NULL)
		return RESULT_ERROR;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return RESULT_ERROR;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	if (type < 0 || index < 0)
		return RESULT_ERROR;
	if (folder->RemoveMsg((eFOLDER_ITEM_TYPE)type, index) != TRUE) {
		result = RESULT_ERROR;
		if (folder->GetErrNo() == ENOSPC)
			result = ENOSPC;
	}
	PfsSync();
	return result;
}

/*
 * mx_RemoveMsgStart(folder, index): the thread removes the message; returns 1, 0 if the thread is busy or an argument
 * is wrong.
 */
static cell AMX_NATIVE_CALL n_mx_RemoveMsgStart(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	int count;
	cell type;
	cell index;
	BOOL result = FALSE;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	if (type < 0 || index < 0)
		return 0;
	if (thread != NULL)
		result = thread->RemoveMsg((eFOLDER_ITEM_TYPE)type, index);
	return result;
}

/* mx_CountMsg(folder, &count): returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_CountMsg(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell *result;

	if (folder == NULL)
		return 0;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetAddress(1, &result);
	if (type >= 0)
		*result = folder->GetMsgMax((eFOLDER_ITEM_TYPE)type);
	else
		*result = 0;
	return 1;
}

/* mx_CountUnread(folder, &count): returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_CountUnread(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell *result;

	if (folder == NULL)
		return 0;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetAddress(1, &result);
	if (type >= 0)
		*result = folder->GetMsgUnreadNum((eFOLDER_ITEM_TYPE)type);
	else
		*result = 0;
	return 1;
}

/* mx_IsReadySend(): returns ACCOUNT_*. */
static cell AMX_NATIVE_CALL n_mx_IsReadySend(AMX *amx, cell *params)
{
	return l_CheckAccountSend();
}

/* mx_IsReadyRecv(): returns ACCOUNT_*. */
static cell AMX_NATIVE_CALL n_mx_IsReadyRecv(AMX *amx, cell *params)
{
	return l_CheckAccountRecv();
}

/* mx_SendCancel(): stops the sending; returns 1, 0 if it has already been stopped or has gone through to the end. */
static cell AMX_NATIVE_CALL n_mx_SendCancel(AMX *amx, cell *params)
{
	CThreadSend *thread = (CThreadSend *)GetThreadClass(THREAD_SEND);
	BOOL result = FALSE;

	if (thread != NULL)
		result = thread->Cancel();
	return result;
}

/* mx_RecvCancel(): stops the receiving; returns 1, 0 if it has already been stopped or has gone through to the end. */
static cell AMX_NATIVE_CALL n_mx_RecvCancel(AMX *amx, cell *params)
{
	CThreadRecv *thread = (CThreadRecv *)GetThreadClass(THREAD_RECV);
	BOOL result = FALSE;

	if (thread != NULL)
		result = thread->Cancel();
	return result;
}

/*
 * mx_RefreshSend(index = -1): sends a message of the queue, or all of them if there is no message index; returns 1, 0
 * if the thread is busy or on error.
 */
static cell AMX_NATIVE_CALL n_mx_RefreshSend(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	CThreadSend *thread;

	if (folder == NULL)
		return 0;
	thread = (CThreadSend *)GetThreadClass(THREAD_SEND);
	if (thread == NULL)
		return 0;

	vector<int> numbers;
	int count;
	cell index;

	numbers.clear();
	mngr.GetArgParamNumber(&count);
	if (count > 0) {
		mngr.GetRefValue(0, &index, 1);
		if (index >= 0) {
			MsgInfo *info = folder->GetMsgInfo(FOLDER_ITEM_QUEUE, index);

			if (info != NULL) {
				numbers.push_back(info->msgnum);
				procmsg_msginfo_free(info);
			}
		}
	}
	return thread->DriveStart(numbers);
}

/* mx_RefreshRecv(): receives the mail; returns 1, 0 if the thread is busy or on error. */
static cell AMX_NATIVE_CALL n_mx_RefreshRecv(AMX *amx, cell *params)
{
	CThreadRecv *thread = (CThreadRecv *)GetThreadClass(THREAD_RECV);

	if (thread == NULL)
		return 0;
	return thread->DriveStart();
}

/* mx_CountAddr(): returns the number of entries of the address book. */
static cell AMX_NATIVE_CALL n_mx_CountAddr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);

	return AddrCountAddr();
}

/* mx_SetAddr(index, text[]): text is "name <address>" or an address; returns SET_ADDR_*. */
static cell AMX_NATIVE_CALL n_mx_SetAddr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char addr[ADDR_TEXT_SIZE]; /* NOTE: bug: not set if the text is empty */
	char name[ADDR_FIELD_SIZE];
	int count;
	cell index;
	int name_len = 0;
	int len;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return SET_ADDR_ARGUMENT;
	mngr.GetRefValue(0, &index, 1);
	mngr.GetRefString(1, s_szText, TEXT_SIZE);
	len = strlen(s_szText);
	if (len >= ADDR_TEXT_SIZE)
		return SET_ADDR_TOO_LONG;
	if (len > 0) {
		if (strchr(s_szText, '<') != NULL) {
			char *fromname = procheader_get_fromname(s_szText);

			name_len = strlen(fromname);
			if (name_len < ADDR_FIELD_SIZE)
				strcpy(name, fromname);
			s_free(fromname);
		} else {
			strcpy(name, "");
		}
		strcpy(addr, s_szText);
		extract_address(addr);
	}
	if (name_len >= ADDR_FIELD_SIZE || strlen(addr) >= ADDR_FIELD_SIZE)
		return SET_ADDR_TOO_LONG;
	AddrSetAddr(index, name, addr);
	PfsSync();
	return SET_ADDR_OK;
}

/*
 * mx_SetAddr2(index, name[], addr[]): mx_SetAddr with the name and the address apart; returns 1, 0 if an argument is
 * missing.
 */
static cell AMX_NATIVE_CALL n_mx_SetAddr2(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char addr[ADDR_FIELD_SIZE];
	char name[ADDR_FIELD_SIZE];
	int count;
	cell index;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &index, 1);
	/* NOTE: bug: a text that does not fit leaves name or addr not set */
	mngr.GetRefString(1, name, sizeof(name));
	mngr.GetRefString(2, addr, sizeof(addr));
	AddrSetAddr(index, name, addr);
	PfsSync();
	return 1;
}

/* mx_RemoveAddr(index): returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_RemoveAddr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int count;
	cell index;

	mngr.GetArgParamNumber(&count);
	if (count < 1)
		return 0;
	mngr.GetRefValue(0, &index, 1);

	int result = AddrSetAddr(index, NULL, NULL);

	PfsSync();
	return result;
}

/* mx_GetAddr2(index, text[], size): text is "name <address>"; returns 1, 0 if an argument is missing. */
static cell AMX_NATIVE_CALL n_mx_GetAddr2(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char addr[ADDR_FIELD_SIZE];
	char name[ADDR_FIELD_SIZE];
	int count;
	cell index;
	cell *dest;
	cell size;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &index, 1);
	mngr.GetAddress(1, &dest);
	mngr.GetRefValue(2, &size, 1);
	memset(dest, 0, size);
	memset(s_szText, 0, size);
	memset(name, 0, sizeof(name));
	memset(addr, 0, sizeof(addr));

	int result = AddrGetAddr(index, name, addr);

	sprintf(s_szText, "%s <%s>", name, addr);
	strlen(s_szText); /* redundant as written */
	amx_SetString(dest, s_szText, 1);
	return result;
}

/* mx_GetAddrName(index, name[], size): returns 1, 0 if an argument is missing. */
static cell AMX_NATIVE_CALL n_mx_GetAddrName(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char name[ADDR_FIELD_SIZE];
	int count;
	cell index;
	cell *dest;
	cell size;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &index, 1);
	mngr.GetAddress(1, &dest);
	mngr.GetRefValue(2, &size, 1);
	memset(dest, 0, size);
	memset(s_szText, 0, size);
	memset(name, 0, sizeof(name));
	AddrGetAddr(index, name, NULL);
	sprintf(s_szText, "%s", name);
	strlen(s_szText); /* redundant as written */
	amx_SetString(dest, s_szText, 1);
	return 1;
}

/* mx_GetAddrAddr(index, addr[], size): returns 1, 0 if an argument is missing. */
static cell AMX_NATIVE_CALL n_mx_GetAddrAddr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char addr[ADDR_FIELD_SIZE];
	int count;
	cell index;
	cell *dest;
	cell size;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &index, 1);
	mngr.GetAddress(1, &dest);
	mngr.GetRefValue(2, &size, 1);
	memset(dest, 0, size);
	memset(s_szText, 0, size);
	memset(addr, 0, sizeof(addr));
	AddrGetAddr(index, NULL, addr);
	sprintf(s_szText, "%s", addr);
	strlen(s_szText); /* redundant as written */
	amx_SetString(dest, s_szText, 1);
	return 1;
}

/* mx_CheckAddr(skip, addr[]): returns the entry with this address, -1 if there is none, -2 on error. */
static cell AMX_NATIVE_CALL n_mx_CheckAddr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char addr[ADDR_TEXT_SIZE]; /* NOTE: bug: not set if the text is longer */
	int count;
	cell skip;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -2;
	mngr.GetRefValue(0, &skip, 1);
	mngr.GetRefString(1, addr, sizeof(addr));
	return AddrCheckAddr(skip, addr);
}

/* mx_DefaultPref(): sets the server settings of the account to their defaults; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_DefaultPref(AMX *amx, cell *params)
{
	PrefsAccount *account = l_GetAccount();
	CConfig *config = GetConfig();

	if (account == NULL)
		return 0;
	account->protocol = A_POP3;
	account->rmmail = FALSE;
	account->set_smtpport = TRUE;
	account->smtpport = DEFAULT_SMTP_PORT;
	account->set_popport = TRUE;
	account->popport = DEFAULT_POP3_PORT;
	account->pop_before_smtp = FALSE;
	account->use_smtp_auth = FALSE;
	config->SetString(&account->smtp_userid, "");
	config->SetString(&account->smtp_passwd, "");
	return 1;
}

/* mx_SetPref(name[], value): returns 1, 0 if there is no setting with this name or on error. */
static cell AMX_NATIVE_CALL n_mx_SetPref(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char name[PREF_NAME_SIZE];
	int count;
	cell *value;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefString(0, name, sizeof(name));
	mngr.GetAddress(1, &value);

	int result = 0;
	PrefsAccount *account = l_GetAccount();
	PrefsCommon *common = l_GetCommon();

	if (account == NULL || common == NULL)
		return 0;
	if (strcmp(name, "CHECK") == 0) {
		common->autochk_newmail = *value;
		result = 1;
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "INTERVAL") == 0) {
		common->autochk_itv = *value;
		result = 1;
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "SOUND") == 0) {
		common->autochk_sound = *value;
		result = 1;
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "SIZE") == 0) {
		account->size_limit = *value;
		result = 1;
	} else if (strcmp(name, "CERTIFY") == 0) {
		account->protocol = (RecvProtocol)*value;
		result = 1;
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "RMMAIL") == 0) {
		account->rmmail = *value;
		result = 1;
	} else if (strcmp(name, "SMTP_PORT") == 0) {
		account->smtpport = *value;
		result = 1;
	} else if (strcmp(name, "POP3_PORT") == 0) {
		account->popport = *value;
		result = 1;
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "SMTPAUTH") == 0) {
		account->use_smtp_auth = *value;
		result = 1;
	} else if (strcmp(name, "POPSMTP") == 0) {
		account->pop_before_smtp = *value;
		result = 1;
	} else if (strcmp(name, "SIG_TYPE") == 0) {
		account->signature_type = *value;
		result = 1;
	} else if (strcmp(name, "QUOTE_NAME") == 0) {
		common->quote_with_name = *value;
		result = 1;
	} else if (strcmp(name, "QUOTE_MARK") == 0) {
		common->quote_start_mark = *value;
		result = 1;
	} else if (strcmp(name, "WITH_QUOTE") == 0) {
		common->reply_with_quote = *value;
		result = 1;
	}
	return result;
}

/* mx_SetPrefStr(name[], text[]): returns 1 also if there is no setting with this name, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_SetPrefStr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char name[PREF_NAME_SIZE];
	char text[HEADER_SIZE];
	int count;
	BOOL result;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefString(0, name, sizeof(name));
	mngr.GetRefString(1, text, sizeof(text));
	result = TRUE;

	PrefsAccount *account = l_GetAccount();
	PrefsCommon *common = l_GetCommon();

	if (account == NULL || common == NULL)
		return 0;
	if (strcmp(name, "USERID") == 0) {
		result = GetConfig()->SetString(&account->userid, text);
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "PASSWD") == 0) {
		result = GetConfig()->SetString(&account->passwd, text);
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "POP3") == 0) {
		result = GetConfig()->SetString(&account->recv_server, text);
		s_bRestartBiff = TRUE;
	} else if (strcmp(name, "SMTP") == 0) {
		result = GetConfig()->SetString(&account->smtp_server, text);
	} else if (strcmp(name, "ADDR") == 0) {
		result = GetConfig()->SetString(&account->address, text);
	} else if (strcmp(name, "NAME") == 0) {
		result = GetConfig()->SetString(&account->name, text);
	} else if (strcmp(name, "SMTPAUTH_USER") == 0) {
		result = GetConfig()->SetString(&account->smtp_userid, text);
	} else if (strcmp(name, "SMTPAUTH_PASS") == 0) {
		result = GetConfig()->SetString(&account->smtp_passwd, text);
	} else if (strcmp(name, "SIG_TEXT") == 0) {
		result = GetConfig()->SetString(&account->signature_text, text);
	} else if (strcmp(name, "QUOTE_TEXT") == 0) {
		result = GetConfig()->SetString(&common->quotemark, text);
	}
	return result;
}

/* mx_GetPref(name[], &value): returns 1 also if there is no setting with this name, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetPref(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char name[PREF_NAME_SIZE];
	int count;
	cell *value;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetRefString(0, name, sizeof(name));
	mngr.GetAddress(1, &value);

	PrefsAccount *account = l_GetAccount();
	PrefsCommon *common = l_GetCommon();

	if (account == NULL || common == NULL)
		return 0;
	if (strcmp(name, "CHECK") == 0)
		*value = common->autochk_newmail;
	else if (strcmp(name, "INTERVAL") == 0)
		*value = common->autochk_itv;
	else if (strcmp(name, "SOUND") == 0)
		*value = common->autochk_sound;
	else if (strcmp(name, "SIZE") == 0)
		*value = account->size_limit;
	else if (strcmp(name, "CERTIFY") == 0)
		*value = account->protocol;
	else if (strcmp(name, "RMMAIL") == 0)
		*value = account->rmmail;
	else if (strcmp(name, "SMTP_PORT") == 0)
		*value = account->smtpport;
	else if (strcmp(name, "POP3_PORT") == 0)
		*value = account->popport;
	else if (strcmp(name, "SMTPAUTH") == 0)
		*value = account->use_smtp_auth;
	else if (strcmp(name, "POPSMTP") == 0)
		*value = account->pop_before_smtp;
	else if (strcmp(name, "SIG_TYPE") == 0)
		*value = account->signature_type;
	else if (strcmp(name, "QUOTE_NAME") == 0)
		*value = common->quote_with_name;
	else if (strcmp(name, "QUOTE_MARK") == 0)
		*value = common->quote_start_mark;
	else if (strcmp(name, "WITH_QUOTE") == 0)
		*value = common->reply_with_quote;
	return 1;
}

/* mx_GetPrefStr(name[], text[], size): text is "" if it is not set; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetPrefStr(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char name[PREF_NAME_SIZE];
	char text[PREF_TEXT_SIZE]; /* NOTE: bug: mx_SetPrefStr accepts longer texts */
	int count;
	cell *dest;
	cell size;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefString(0, name, sizeof(name));
	mngr.GetAddress(1, &dest);
	mngr.GetRefValue(2, &size, 1);
	memset(text, 0, sizeof(text));

	PrefsAccount *account = l_GetAccount();
	PrefsCommon *common = l_GetCommon();

	if (account == NULL || common == NULL)
		return 0;
	if (strcmp(name, "USERID") == 0 && account->userid != NULL)
		strcpy(text, account->userid);
	else if (strcmp(name, "PASSWD") == 0 && account->passwd != NULL)
		strcpy(text, GetConfig()->GetPassword(account->passwd));
	else if (strcmp(name, "POP3") == 0 && account->recv_server != NULL)
		strcpy(text, account->recv_server);
	else if (strcmp(name, "SMTP") == 0 && account->smtp_server != NULL)
		strcpy(text, account->smtp_server);
	else if (strcmp(name, "ADDR") == 0 && account->address != NULL)
		strcpy(text, account->address);
	else if (strcmp(name, "NAME") == 0 && account->name != NULL)
		strcpy(text, account->name);
	else if (strcmp(name, "SMTPAUTH_USER") == 0 && account->smtp_userid != NULL)
		strcpy(text, account->smtp_userid);
	else if (strcmp(name, "SMTPAUTH_PASS") == 0 && account->smtp_passwd != NULL)
		strcpy(text, GetConfig()->GetPassword(account->smtp_passwd));
	else if (strcmp(name, "SIG_TEXT") == 0 && account->signature_text != NULL)
		strcpy(text, account->signature_text);
	else if (strcmp(name, "QUOTE_TEXT") == 0 && common->quotemark != NULL)
		strcpy(text, common->quotemark);
	if (size - 1 < strlen(text))
		text[size - 1] = '\0';
	amx_SetString(dest, text, 1);
	return 1;
}

/*
 * The start of the natives (folder, index, text[], size, ...), which write in text something of a message: reads these
 * arguments, or returns error.
 */
#define READ_TEXT_ARGS(error) \
	if (folder == NULL) \
		return error; \
	mngr.GetArgParamNumber(&count); \
	if (count < 4) \
		return error; \
	mngr.GetRefValue(0, &type, 1); \
	mngr.GetRefValue(1, &index, 1); \
	mngr.GetAddress(2, &dest); \
	mngr.GetRefValue(3, &size, 1)

/* Clears the text of the script and the work buffers. */
#define CLEAR_TEXT() \
	memset(dest, 0, size); \
	memset(s_szText, 0, size); \
	memset(s_szBody, 0, size)

/*
 * mx_SetMsgBody(text[]): sets the text that mx_GetMsgBody* and mx_GetMsgQBodyBlock read if folder or index is
 * negative; returns 1, 0 on error.
 */
static cell AMX_NATIVE_CALL n_mx_SetMsgBody(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int count;

	mngr.GetArgParamNumber(&count);
	if (count < 1)
		return 0;
	mngr.GetRefString(0, s_szBody, TEXT_SIZE);
	s_szBody[TEXT_SIZE - 1] = '\0';
	return 1;
}

/* mx_GetMsgBodyBlock(folder, index, body[], size): returns 1 if the text has been cut, 0 if not, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgBodyBlock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int cut = 0;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;

	READ_TEXT_ARGS(-1);
	memset(dest, 0, size);
	if (type >= 0 && index >= 0) {
		memset(s_szBody, 0, size);
		if (folder->GetMsgText((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
			return -1;
		s_szBody[TEXT_SIZE - 1] = '\0';
	}
	l_CutText(s_szBody, size, &cut);
	amx_SetString(dest, s_szBody, 1);
	return cut;
}

/*
 * mx_GetMsgQBodyBlock(folder, index, body[], size, quote_mark[], head[], tail[]): returns 1 if the text has been cut,
 * 0 if not, -1 on error.
 */
static cell AMX_NATIVE_CALL n_mx_GetMsgQBodyBlock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int cut = 0;
	char head[QUOTE_SIZE];
	char tail[QUOTE_SIZE];
	char quote_mark[QUOTE_MARK_SIZE];
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 7)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	mngr.GetAddress(2, &dest);
	mngr.GetRefValue(3, &size, 1);
	mngr.GetRefString(4, quote_mark, sizeof(quote_mark));
	mngr.GetRefString(5, head, sizeof(head));
	mngr.GetRefString(6, tail, sizeof(tail));
	memset(dest, 0, size);
	memset(s_szText, 0, size);
	if (type >= 0 && index >= 0) {
		memset(s_szBody, 0, size);
		if (folder->GetMsgText((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
			return -1;
		s_szBody[TEXT_SIZE - 1] = '\0';
	}
	if (strlen(quote_mark) > 0) {
		cut = l_QuoteText(s_szBody, quote_mark, head, tail, size, -1);
		amx_SetString(dest, s_szBody, 1);
	} else {
		int head_len = strlen(head);
		int tail_len = strlen(tail);

		l_CutText(s_szBody, size - head_len - tail_len - 1, &cut);
		sprintf(s_szText, "%s%s\n%s", head, s_szBody, tail);
		amx_SetString(dest, s_szText, 1);
	}
	return cut;
}

/*
 * mx_GetMsgBodyStart(folder, index, body[], size, quote_mark[] = "", head[] = "", tail[] = ""): the thread reads the
 * text; returns 1, 0 if the thread is busy or an argument is missing.
 */
static cell AMX_NATIVE_CALL n_mx_GetMsgBodyStart(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;

	mngr.GetArgParamNumber(&count);
	if (count < 4)
		return 0;
	/* NOTE: bug: these are written even if the thread is busy, perhaps reading them */
	memset(s_szQuoteMark, 0, sizeof(s_szQuoteMark));
	memset(s_szHead, 0, sizeof(s_szHead));
	memset(s_szTail, 0, sizeof(s_szTail));
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	mngr.GetAddress(2, &dest);
	mngr.GetRefValue(3, &size, 1);
	if (count >= 5)
		mngr.GetRefString(4, s_szQuoteMark, sizeof(s_szQuoteMark));
	if (count >= 6)
		mngr.GetRefString(5, s_szHead, sizeof(s_szHead));
	if (count >= 7)
		mngr.GetRefString(6, s_szTail, sizeof(s_szTail));
	/* NOTE: bug: thread is not tested: it is NULL if the threads could not be started */
	return thread->GetMailbody((eFOLDER_ITEM_TYPE)type, index, dest, size, s_szBody, s_szText, TEXT_SIZE,
	    s_szQuoteMark, s_szHead, s_szTail);
}

/* The end of the natives below: gives the addresses that are in s_szBody. */
#define RETURN_ADDRESS_LIST(flags) \
	text = l_FormatAddressList(s_szBody, size, &cut, flags); \
	if (text != NULL) { \
		amx_SetString(dest, text, 1); \
		s_free(text); \
		return cut; \
	} \
	return -1

/*
 * The natives on the From, To, Cc and Bcc headers, which getter reads. They return 1 if the text has been cut, 0 if
 * not, -1 on error.
 */

/* The whole header; flags are ADDRESS_*. */
#define GET_ADDRESS_LIST(getter) \
	CAmxMngr mngr(amx, params); \
	cell flags = 0; \
	CDataFolder *folder = GetDataFolder(); \
	int count; \
	cell type; \
	cell index; \
	cell *dest; \
	cell size; \
	int cut; \
	char *text; \
\
	READ_TEXT_ARGS(-1); \
	if (count >= 5) \
		mngr.GetRefValue(4, &flags, 1); \
	CLEAR_TEXT(); \
	if (folder->getter((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE) \
		return -1; \
	s_szBody[TEXT_SIZE - 1] = '\0'; \
	RETURN_ADDRESS_LIST(flags)

/* The address alone. */
#define GET_ADDRESS_ADDR(getter) \
	CAmxMngr mngr(amx, params); \
	CDataFolder *folder = GetDataFolder(); \
	int count; \
	cell type; \
	cell index; \
	cell *dest; \
	cell size; \
	int cut; \
	char *text; \
\
	READ_TEXT_ARGS(-1); \
	CLEAR_TEXT(); \
	if (folder->getter((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE) \
		return -1; \
	extract_address(s_szBody); \
	s_szBody[TEXT_SIZE - 1] = '\0'; \
	RETURN_ADDRESS_LIST(0)

/* The name alone, or the address if there is no name. */
#define GET_ADDRESS_NAME(getter) \
	CAmxMngr mngr(amx, params); \
	CDataFolder *folder = GetDataFolder(); \
	int count; \
	cell type; \
	cell index; \
	cell *dest; \
	cell size; \
	int cut; \
	char *name; \
	char *text; \
\
	READ_TEXT_ARGS(-1); \
	CLEAR_TEXT(); \
	if (folder->getter((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE) \
		return -1; \
	name = procheader_get_fromname(s_szBody); \
	strcpy(s_szBody, name); \
	s_free(name); \
	RETURN_ADDRESS_LIST(0)

/* mx_GetMsgFrom(folder, index, text[], size, flags = 0) */
static cell AMX_NATIVE_CALL n_mx_GetMsgFrom(AMX *amx, cell *params)
{
	GET_ADDRESS_LIST(GetMsgFrom);
}

/* mx_GetMsgFromAddr(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgFromAddr(AMX *amx, cell *params)
{
	GET_ADDRESS_ADDR(GetMsgFrom);
}

/* mx_GetMsgFromName(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgFromName(AMX *amx, cell *params)
{
	GET_ADDRESS_NAME(GetMsgFrom);
}

/*
 * mx_GetMsgReplyTo(folder, index, text[], size, no_from = 0, flags = 0): the Reply-To header, or if there is none the
 * From header, unless no_from is 1; returns 1 if the text has been cut, 0 if not, -1 on error.
 */
static cell AMX_NATIVE_CALL n_mx_GetMsgReplyTo(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	cell no_from = 0;
	cell flags = 0;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int cut;
	char *text;

	READ_TEXT_ARGS(-1);
	if (count >= 5)
		mngr.GetRefValue(4, &no_from, 1);
	if (count >= 6)
		mngr.GetRefValue(5, &flags, 1);
	CLEAR_TEXT();
	if (folder->GetMsgReplyTo((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE
	    || strlen(s_szBody) == 0) {
		if (folder->GetMsgFrom((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
			return -1;
		if (strlen(s_szBody) == 0 || no_from == 1)
			return -1;
	}
	s_szBody[TEXT_SIZE - 1] = '\0';
	RETURN_ADDRESS_LIST(flags);
}

/* mx_GetMsgTo(folder, index, text[], size, flags = 0) */
static cell AMX_NATIVE_CALL n_mx_GetMsgTo(AMX *amx, cell *params)
{
	GET_ADDRESS_LIST(GetMsgTo);
}

/* mx_GetMsgToAddr(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgToAddr(AMX *amx, cell *params)
{
	GET_ADDRESS_ADDR(GetMsgTo);
}

/* mx_GetMsgToName(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgToName(AMX *amx, cell *params)
{
	GET_ADDRESS_NAME(GetMsgTo);
}

/* mx_GetMsgCc(folder, index, text[], size, flags = 0) */
static cell AMX_NATIVE_CALL n_mx_GetMsgCc(AMX *amx, cell *params)
{
	GET_ADDRESS_LIST(GetMsgCc);
}

/* mx_GetMsgCcAddr(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgCcAddr(AMX *amx, cell *params)
{
	GET_ADDRESS_ADDR(GetMsgCc);
}

/* mx_GetMsgCcName(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgCcName(AMX *amx, cell *params)
{
	GET_ADDRESS_NAME(GetMsgCc);
}

/* mx_GetMsgBcc(folder, index, text[], size, flags = 0) */
static cell AMX_NATIVE_CALL n_mx_GetMsgBcc(AMX *amx, cell *params)
{
	GET_ADDRESS_LIST(GetMsgBcc);
}

/* mx_GetMsgBccAddr(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgBccAddr(AMX *amx, cell *params)
{
	GET_ADDRESS_ADDR(GetMsgBcc);
}

/* mx_GetMsgBccName(folder, index, text[], size) */
static cell AMX_NATIVE_CALL n_mx_GetMsgBccName(AMX *amx, cell *params)
{
	GET_ADDRESS_NAME(GetMsgBcc);
}

/* mx_GetMsgXMailer(folder, index, text[], size): returns 1 if the text has been cut, 0 if not, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgXMailer(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int cut = 0;
	int len;

	READ_TEXT_ARGS(-1);
	CLEAR_TEXT();
	if (folder->GetMsgXMailer((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
		return -1;
	s_szBody[TEXT_SIZE - 1] = '\0';
	len = strlen(s_szBody) + 1;
	if (len > size) {
		s_szBody[size - 1] = '\0';
		cut = 1;
	}
	amx_SetString(dest, s_szBody, 1);
	return cut;
}

/*
 * mx_GetMsgSubject(folder, index, text[], size, strip = STRIP_NONE): returns 1 if the text has been cut, 0 if not, -1
 * on error.
 */
static cell AMX_NATIVE_CALL n_mx_GetMsgSubject(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	cell strip = STRIP_NONE;
	int cut = 0;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	char *text;

	READ_TEXT_ARGS(-1);
	if (count >= 5)
		mngr.GetRefValue(4, &strip, 1);
	CLEAR_TEXT();
	if (folder->GetMsgSubject((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
		return -1;
	s_szBody[TEXT_SIZE - 1] = '\0';
	text = s_strdup(s_szBody);
	switch (strip) {
	case STRIP_NONE:
		break;
	case STRIP_REPLY:
		l_TrimRe(text);
		break;
	case STRIP_FORWARD:
		l_TrimFw(text);
		break;
	}
	l_CutText(text, size, &cut);
	amx_SetString(dest, text, 1);
	s_free(text);
	return cut;
}

/* The rest of the natives that give the date of a message: format is that of strftime, "" for the header as it is. */
#define RETURN_MSG_DATE(format) \
	if (folder->GetMsgDate((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE) \
		return 0; \
	if (strlen(format) != 0) { \
		if (strcmp(common->date_format, format) != 0) \
			GetConfig()->SetString(&common->date_format, format); \
		procheader_date_parse(s_szText, s_szBody, TEXT_SIZE); \
	} else { \
		strcpy(s_szText, s_szBody); \
	} \
	len = strlen(s_szText) + 1; \
	if (len > size) \
		s_szText[size - 1] = '\0'; \
	amx_SetString(dest, s_szText, 1); \
	return 1

/*
 * mx_GetMsgDate(folder, index, text[], size, format[] = ""): the Date header, written with format (strftime) if there
 * is one; returns 1, 0 on error.
 */
static cell AMX_NATIVE_CALL n_mx_GetMsgDate(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char format[DATE_FORMAT_SIZE] = "";
	PrefsCommon *common = l_GetCommon();
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int len;

	READ_TEXT_ARGS(0);
	if (count >= 5)
		mngr.GetRefString(4, format, sizeof(format));
	else
		strcpy(format, "");
	CLEAR_TEXT();
	RETURN_MSG_DATE(format);
}

/* mx_GetMsgDateYMD(folder, index, text[], size): the date in the notation of the system; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgDateYMD(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char format[DATE_FORMAT_SIZE] = "";
	int date_notation = BNAPI::GetSystemParam(SYS_DATE_NOTATION);
	PrefsCommon *common = l_GetCommon();
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int len;

	READ_TEXT_ARGS(0);
	CLEAR_TEXT();
	switch (date_notation) {
	case DATE_NOTATION_YMD:
		strcpy(format, "%y/%m/%d");
		break;
	case DATE_NOTATION_MDY:
		strcpy(format, "%m/%d/%y");
		break;
	case DATE_NOTATION_DMY:
		strcpy(format, "%d/%m/%y");
		break;
	default:
		strcpy(format, "");
		break;
	}
	RETURN_MSG_DATE(format);
}

/* mx_GetMsgDateYMDHM(folder, index, text[], size): mx_GetMsgDateYMD with the time. */
static cell AMX_NATIVE_CALL n_mx_GetMsgDateYMDHM(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	char format[DATE_FORMAT_SIZE] = "";
	int date_notation = BNAPI::GetSystemParam(SYS_DATE_NOTATION);
	int time_notation = BNAPI::GetSystemParam(SYS_TIME_NOTATION);
	PrefsCommon *common = l_GetCommon();
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int len;

	READ_TEXT_ARGS(0);
	CLEAR_TEXT();
	switch (date_notation) {
	case DATE_NOTATION_YMD:
		if (time_notation == TIME_NOTATION_24H)
			strcpy(format, "%y/%m/%d %H:%M");
		else
			strcpy(format, "%y/%m/%d %I:%M %p");
		break;
	case DATE_NOTATION_MDY:
		if (time_notation == TIME_NOTATION_24H)
			strcpy(format, "%m/%d/%y %H:%M");
		else
			strcpy(format, "%m/%d/%y %I:%M %p");
		break;
	case DATE_NOTATION_DMY:
		if (time_notation == TIME_NOTATION_24H)
			strcpy(format, "%d/%m/%y %H:%M");
		else
			strcpy(format, "%d/%m/%y %I:%M %p");
		break;
	default:
		strcpy(format, "");
		break;
	}
	RETURN_MSG_DATE(format);
}

/* mx_GetMsgUnread(folder, index, text[], size): text is "0" or "1"; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgUnread(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int len;

	READ_TEXT_ARGS(0);
	CLEAR_TEXT();
	sprintf(s_szText + strlen(s_szText), "%d", folder->GetMsgFlagUnread((eFOLDER_ITEM_TYPE)type, index) ? 1 : 0);
	len = strlen(s_szText) + 1;
	if (len > size)
		s_szText[size - 1] = '\0';
	amx_SetString(dest, s_szText, 1);
	return 1;
}

/* mx_GetMsgLock(folder, index, text[], size): text is "0" or "1"; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgLock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell *dest;
	cell size;
	int len;

	READ_TEXT_ARGS(0);
	s_szText[0] = '\0'; /* redundant as written */
	if (type < 0)
		return 0;
	CLEAR_TEXT();
	sprintf(s_szText + strlen(s_szText), "%d", folder->GetMsgFlagLock((eFOLDER_ITEM_TYPE)type, index) ? 1 : 0);
	len = strlen(s_szText) + 1;
	if (len > size)
		s_szText[size - 1] = '\0';
	amx_SetString(dest, s_szText, 1);
	return 1;
}

/* mx_GetMsgSize(folder, index): returns the size of the message in bytes, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgSize(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int size = -1;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	if (type < 0)
		return -1;
	if (!folder->GetMsgSize((eFOLDER_ITEM_TYPE)type, index, &size))
		return -1;
	return size;
}

/*
 * mx_SyncRecv(&count, &mail_total, &done, &total, &left): the progress of the receiving; every argument can be left
 * out. Returns THREAD_PHASE_*.
 */
static cell AMX_NATIVE_CALL n_mx_SyncRecv(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CThreadRecv *thread = (CThreadRecv *)GetThreadClass(THREAD_RECV);
	int count;
	cell *file_num;
	cell *file_total;
	cell *done;
	cell *total;
	cell *left;

	if (thread == NULL)
		return THREAD_PHASE_NONE;
	mngr.GetArgParamNumber(&count);
	if (count >= 1) {
		mngr.GetAddress(0, &file_num);
		*file_num = thread->GetReadFileNum();
	}
	if (count >= 2) {
		mngr.GetAddress(1, &file_total);
		*file_total = thread->GetReadFileNumTotal();
	}
	if (count >= 3) {
		mngr.GetAddress(2, &done);
		*done = thread->GetCount();
	}
	if (count >= 4) {
		mngr.GetAddress(3, &total);
		*total = thread->GetTotal();
	}
	if (count >= 5) {
		mngr.GetAddress(4, &left);
		*left = thread->GetRemainNum();
	}
	return thread->GetThreadPhase();
}

/*
 * mx_SyncRecvError(): returns the error of the last receiving (PS_* of pop.h or ENOSPC), 0 if there was none. It is
 * PS_IOERR also if it was stopped in the middle of a message.
 */
static cell AMX_NATIVE_CALL n_mx_SyncRecvError(AMX *amx, cell *params)
{
	CThreadRecv *thread = (CThreadRecv *)GetThreadClass(THREAD_RECV);

	if (thread == NULL)
		return 0;
	return thread->GetErrorVal();
}

/*
 * mx_SyncSend(&count, &mail_total, &done, &total, &last_no): the progress of the sending; every argument can be left
 * out. Returns THREAD_PHASE_*.
 */
static cell AMX_NATIVE_CALL n_mx_SyncSend(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CThreadSend *thread = (CThreadSend *)GetThreadClass(THREAD_SEND);
	int count;
	cell *file_num;
	cell *file_total;
	cell *done;
	cell *total;
	cell *last_number;

	if (thread == NULL)
		return THREAD_PHASE_NONE;
	mngr.GetArgParamNumber(&count);
	if (count >= 1) {
		mngr.GetAddress(0, &file_num);
		*file_num = thread->GetSendFileNum();
	}
	if (count >= 2) {
		mngr.GetAddress(1, &file_total);
		*file_total = thread->GetSendFileNumTotal();
	}
	if (count >= 3) {
		mngr.GetAddress(2, &done);
		*done = thread->GetCount();
	}
	if (count >= 4) {
		mngr.GetAddress(3, &total);
		*total = thread->GetTotal();
	}
	if (count >= 5) {
		mngr.GetAddress(4, &last_number);
		*last_number = thread->GetLastMsgNum();
	}
	return thread->GetThreadPhase();
}

/* mx_SyncSendError(): returns the error of the last sending (SEND_*, PS_* or ENOSPC), 0 if there was none. */
static cell AMX_NATIVE_CALL n_mx_SyncSendError(AMX *amx, cell *params)
{
	CThreadSend *thread = (CThreadSend *)GetThreadClass(THREAD_SEND);

	if (thread == NULL)
		return 0;
	return thread->GetErrorVal();
}

/*
 * mx_SortMsgBlock(folder, key, order, &index): index, which can be left out, is updated to the new place of the
 * message; returns RESULT_OK, RESULT_ERROR or ENOSPC.
 */
static cell AMX_NATIVE_CALL n_mx_SortMsgBlock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	cell *index = NULL;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell key;
	cell order;
	int number = -1;

	if (folder == NULL)
		return RESULT_ERROR;
	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return RESULT_ERROR;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &key, 1);
	mngr.GetRefValue(2, &order, 1);
	if (count >= 4)
		mngr.GetAddress(3, &index);
	if (index != NULL) {
		MsgInfo *info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)type, *index);

		if (info != NULL) {
			number = info->msgnum;
			procmsg_msginfo_free(info);
		}
	}
	if (folder->SetSort((eFOLDER_ITEM_TYPE)type, (FolderSortKey)key, (FolderSortType)order) == TRUE) {
		if (index != NULL && number >= 0)
			*index = folder->GetLineFromMsgNumber((eFOLDER_ITEM_TYPE)type, number);
	} else {
		if (folder->GetErrNo() == ENOSPC)
			return ENOSPC;
		return RESULT_ERROR;
	}
	return RESULT_OK;
}

/*
 * mx_SortMsgStart(the arguments of mx_SortMsgBlock): the thread sorts the folder; returns 1, 0 if the thread is busy or
 * an argument is missing.
 */
static cell AMX_NATIVE_CALL n_mx_SortMsgStart(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	cell *index = NULL;
	int count;
	cell type;
	cell key;
	cell order;
	BOOL result = FALSE;

	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &key, 1);
	mngr.GetRefValue(2, &order, 1);
	if (count >= 4)
		mngr.GetAddress(3, &index);
	if (thread != NULL)
		result = thread->SetSort((eFOLDER_ITEM_TYPE)type, (FolderSortKey)key, (FolderSortType)order, index);
	return result;
}

/* mx_GetMsgOrder(folder, &key, &order): returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetMsgOrder(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell *key;
	cell *order;

	if (folder == NULL)
		return 0;
	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetAddress(1, &key);
	mngr.GetAddress(2, &order);
	*key = folder->GetSortKey((eFOLDER_ITEM_TYPE)type);
	*order = folder->GetSortOrder((eFOLDER_ITEM_TYPE)type);
	return 1;
}

/* mx_SetMsgStatus(folder, index, status): returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_SetMsgStatus(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell status;

	if (folder == NULL)
		return 0;
	mngr.GetArgParamNumber(&count);
	if (count < 3)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	mngr.GetRefValue(2, &status, 1);
	switch (status) {
	case STATUS_READ:
		if (folder->SetMsgFlagRead((eFOLDER_ITEM_TYPE)type, index) != TRUE)
			return 0;
		break;
	case STATUS_UNREAD:
		if (folder->SetMsgFlagUnread((eFOLDER_ITEM_TYPE)type, index) != TRUE)
			return 0;
		break;
	case STATUS_LOCK:
		if (folder->SetMsgFlagLock((eFOLDER_ITEM_TYPE)type, index) != TRUE)
			return 0;
		break;
	case STATUS_UNLOCK:
		if (folder->SetMsgFlagUnlock((eFOLDER_ITEM_TYPE)type, index) != TRUE)
			return 0;
		break;
	}
	return 1;
}

/* mx_Restart(): saves the settings, and applies those of the check for new mail; returns 1. */
static cell AMX_NATIVE_CALL n_mx_Restart(AMX *amx, cell *params)
{
	GetConfig()->Save();
	if (s_bRestartBiff == TRUE) {
		Biff::Init(1);
		s_bRestartBiff = FALSE;
	}
	PfsSync();
	return 1;
}

/*
 * Writes the lines that come before a message of the queue. send_message_queue reads the sender (S), the server (SSV),
 * the recipients (R) and the account (AID); the other ones are always the same.
 */
#define WRITE_QUEUE_HEADER(fp, account) \
	pfs_fprintf(fp, "AF:\nNF:0\nPS:10\nSRH:1\nSFN:\nDSR:\n"); \
	pfs_fprintf(fp, "MID:\n"); \
	pfs_fprintf(fp, "CFG:\nPT:0\n"); \
	if (account->address != NULL) \
		strcpy(s_szText, account->address); \
	else \
		strcpy(s_szText, ""); \
	pfs_fprintf(fp, "S:%s\n", s_szText); \
	pfs_fprintf(fp, "RQ:\n"); \
	if (account->smtp_server != NULL) \
		strcpy(s_szText, account->smtp_server); \
	else \
		strcpy(s_szText, ""); \
	pfs_fprintf(fp, "SSV:%s\n", s_szText); \
	pfs_fprintf(fp, "NSV:\nSSH:\n"); \
	pfs_fprintf(fp, "R:%s", s_szTo); \
	if (strlen(s_szCc) != 0) \
		pfs_fprintf(fp, ",%s", s_szCc); \
	if (strlen(s_szBcc) != 0) \
		pfs_fprintf(fp, ",%s", s_szBcc); \
	pfs_fprintf(fp, "\n"); \
	pfs_fprintf(fp, "AID:%d\n", account->account_id); \
	pfs_fprintf(fp, "\n")

/*
 * mx_SetMsgBlock(folder, index, to[], cc[], bcc[], subject[], body[], mode, src_folder, src_index, &error): adds a
 * message to folder; index is not used, mode tells how the message is related to the source one, and error, which can
 * be left out, is set to the errno. Returns the index of the new message, -1 on error.
 */
static cell AMX_NATIVE_CALL n_mx_SetMsgBlock(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	cell *error = NULL;
	int result = -1;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell mode;
	cell src_type;
	cell src_index;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 10)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	mngr.GetRefString(2, s_szTo, sizeof(s_szTo));
	mngr.GetRefString(3, s_szCc, sizeof(s_szCc));
	mngr.GetRefString(4, s_szBcc, sizeof(s_szBcc));
	mngr.GetRefString(5, s_szSubject, sizeof(s_szSubject));
	mngr.GetRefString(6, s_szBody, sizeof(s_szBody));
	mngr.GetRefValue(7, &mode, 1);
	mngr.GetRefValue(8, &src_type, 1);
	mngr.GetRefValue(9, &src_index, 1);
	if (count >= 11)
		mngr.GetAddress(10, &error);

	BOOL mounted;
	string uri(TMP_FILE_URI);
	string path = PfsConvUri(uri, &mounted);
	const char *file = path.c_str();
	PFSFile *fp = pfs_fopen(file, "wb");

	if (fp == NULL)
		return -1;
	if (type >= 0) {
		PrefsAccount *account = l_GetAccount();
		MsgInfo *info;
		char from[HEADER_SIZE]; /* NOTE: bug: too small for the longest name and address together */
		char *message;

		if (account == NULL) {
			pfs_fclose(fp);
			return -1;
		}
		if (type == FOLDER_ITEM_QUEUE) {
			WRITE_QUEUE_HEADER(fp, account);
		}
		/* Read in every mode: in WRITE_REWRITE too the References header is that of a reply to it. */
		info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)src_type, src_index);
		if (account->name == NULL && account->address != NULL)
			sprintf(from, "%s", account->address);
		else if (account->name != NULL && account->address != NULL)
			sprintf(from, "%s <%s>", account->name, account->address);
		else
			strcpy(from, "");
		compose_build_mailmsg(&message, s_szTo, s_szCc, s_szBcc, NULL, from, s_szSubject, s_szBody, info,
		    (ComposeMode)mode);
		pfs_fwrite(message, 1, strlen(message), fp);
		compose_free_mailmsg(message);
		if (info != NULL)
			procmsg_msginfo_free(info);
	} else {
		pfs_fprintf(fp, "");
	}
	pfs_fclose(fp);
	if (type >= 0) {
		int number = folder->AddMsgFile((eFOLDER_ITEM_TYPE)type, (char *)file, TRUE, TRUE, TRUE);

		if (number < 0 && error != NULL)
			*error = errno;
		result = folder->GetLineFromMsgNumber((eFOLDER_ITEM_TYPE)type, number);
	}
	PfsSync();
	return result;
}

/*
 * mx_SetMsgStart(the arguments of mx_SetMsgBlock): the thread adds the message, and sets error. The source is not read
 * in WRITE_NEW and WRITE_REWRITE, and then mode has no effect. Returns 1, 0 if the thread is busy or on error.
 */
static cell AMX_NATIVE_CALL n_mx_SetMsgStart(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	cell *error = NULL;
	BOOL result = FALSE;
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	cell mode;
	cell src_type;
	cell src_index;

	if (folder == NULL)
		return 0;
	mngr.GetArgParamNumber(&count);
	if (count < 10)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	mngr.GetRefString(2, s_szTo, sizeof(s_szTo));
	mngr.GetRefString(3, s_szCc, sizeof(s_szCc));
	mngr.GetRefString(4, s_szBcc, sizeof(s_szBcc));
	mngr.GetRefString(5, s_szSubject, sizeof(s_szSubject));
	mngr.GetRefString(6, s_szBody, sizeof(s_szBody));
	mngr.GetRefValue(7, &mode, 1);
	mngr.GetRefValue(8, &src_type, 1);
	mngr.GetRefValue(9, &src_index, 1);
	if (count >= 11)
		mngr.GetAddress(10, &error);

	BOOL mounted;
	string uri(TMP_FILE_URI);
	string path = PfsConvUri(uri, &mounted);
	const char *file = path.c_str();
	PFSFile *fp = pfs_fopen(file, "wb");

	if (fp == NULL)
		return 0;
	/* NOTE: bug: the file is written even if the thread is busy, perhaps adding this same file */
	if (type >= 0) {
		PrefsAccount *account = l_GetAccount();
		MsgInfo *info;
		char from[HEADER_SIZE]; /* NOTE: bug: too small for the longest name and address together */
		char *message;

		if (account == NULL) {
			pfs_fclose(fp);
			return 0;
		}
		if (type == FOLDER_ITEM_QUEUE) {
			WRITE_QUEUE_HEADER(fp, account);
		}
		info = NULL;
		/* NOTE: bug: WRITE_FROM_ARGS has no source, but takes the References of the message at src_index */
		if (mode != WRITE_NEW && mode != WRITE_REWRITE)
			info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)src_type, src_index);
		if (account->name == NULL && account->address != NULL)
			sprintf(from, "%s", account->address);
		else if (account->name != NULL && account->address != NULL)
			sprintf(from, "%s <%s>", account->name, account->address);
		else
			strcpy(from, "");
		compose_build_mailmsg(&message, s_szTo, s_szCc, s_szBcc, NULL, from, s_szSubject, s_szBody, info,
		    (ComposeMode)mode);
		pfs_fwrite(message, 1, strlen(message), fp);
		compose_free_mailmsg(message);
		if (info != NULL)
			procmsg_msginfo_free(info);
	} else {
		pfs_fprintf(fp, "");
	}
	pfs_fclose(fp);
	if (thread != NULL)
		result = thread->AddFolder((eFOLDER_ITEM_TYPE)type, (char *)file, error);
	return result;
}

/* mx_IsMultiPart(folder, index): returns 1 for a multipart message, 0 if it is not, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_IsMultiPart(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	if (type < 0)
		return -1;

	MsgInfo *info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)type, index);

	if (info == NULL)
		return -1;

	int result = MSG_IS_MIME(info->flags);

	procmsg_msginfo_free(info);
	return result;
}

/*
 * mx_GetFree(): returns the free space of the partition in KB, without the margins: negative if there is none, -1 on
 * error.
 */
static cell AMX_NATIVE_CALL n_mx_GetFree(AMX *amx, cell *params)
{
	unsigned long long size;

	if (BBgetBNPFSPartitionFreeSize("pfs:" PARTITION, &size) == 0)
		return (size - MAILER_MARGIN) / 1024;
	return -1;
}

/* mx_GetInitResult(&failed, &config): config is PREFS_ACCOUNT_BAD_* bits; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_GetInitResult(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CConfig *config = GetConfig();
	int count;
	cell *failed;
	cell *config_result;

	mngr.GetArgParamNumber(&count);
	if (count < 2 || config == NULL)
		return 0; /* NOTE: bug: config is NULL if l_Init failed, so *failed is never set to 1 */
	mngr.GetAddress(0, &failed);
	if (s_bInit == TRUE)
		*failed = 0;
	else
		*failed = 1;
	mngr.GetAddress(1, &config_result);
	*config_result = config->GetReadConfigResult();
	return 1;
}

/* mx_GetNetworkUp(): returns whether the network is up. */
static cell AMX_NATIVE_CALL n_mx_GetNetworkUp(AMX *amx, cell *params)
{
	return BNAPI::GetSystemParam(SYS_NETWORK_UP);
}

/* mx_CheckToCcBcc(folder, index): returns where the address of the account is (ADDRESSED_*), -1 on error. */
static cell AMX_NATIVE_CALL n_mx_CheckToCcBcc(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int result = -1;
	PrefsAccount *account;
	int count;
	cell type;
	cell index;
	MsgInfo *info;
	GSList *list;
	GSList *addr;

	if (folder == NULL)
		return -1;
	account = l_GetAccount();
	if (account == NULL || account->address == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);
	if (type < 0)
		return -1;
	info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)type, index);
	if (info == NULL)
		return -1;
	list = address_list_append(NULL, info->to);
	for (addr = list; addr != NULL; addr = addr->next) {
		if (strcmp((char *)addr->data, account->address) == 0) {
			result = ADDRESSED_TO;
			break;
		}
	}
	slist_free_strings(list); /* NOTE: bug: the nodes of the list are not freed, here and below */
	if (result < 0) {
		procmsg_msginfo_free(info);
		memset(s_szBody, 0, sizeof(s_szBody));
		if (folder->GetMsgCc((eFOLDER_ITEM_TYPE)type, index, s_szBody, TEXT_SIZE) != TRUE)
			return ADDRESSED_BCC;
		s_szBody[TEXT_SIZE - 1] = '\0';
		list = address_list_append(NULL, s_szBody);
		for (addr = list; addr != NULL; addr = addr->next) {
			if (strcmp((char *)addr->data, account->address) == 0) {
				result = ADDRESSED_CC;
				break;
			}
		}
		slist_free_strings(list);
		if (result < 0)
			return ADDRESSED_BCC;
	}
	return result; /* NOTE: bug: info is not freed if the address is in To */
}

/* mx_TrimString(text[], length): cuts a longer text after length characters and adds "..."; returns 1, 0 on error. */
static cell AMX_NATIVE_CALL n_mx_TrimString(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	int count;
	cell *dest;
	cell length;
	char *text;

	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return 0;
	mngr.GetAddress(0, &dest);
	mngr.GetRefString(0, s_szBody, TEXT_SIZE);
	mngr.GetRefValue(1, &length, 1);
	if (dest == NULL || strlen(s_szBody) == 0)
		return 0;
	text = l_TrimString(s_szBody, l_CountByte(s_szBody, length));
	amx_SetString(dest, text, 1);
	s_free(text);
	return 1;
}

/* mx_Line2MsgNum(folder, index): returns the number of the message, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_Line2MsgNum(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell index;
	int number = -1;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &index, 1);

	MsgInfo *info = folder->GetMsgInfo((eFOLDER_ITEM_TYPE)type, index);

	if (info != NULL) {
		number = info->msgnum;
		procmsg_msginfo_free(info);
	}
	return number;
}

/* mx_MsgNum2Line(folder, number): returns the index of the message, -1 on error. */
static cell AMX_NATIVE_CALL n_mx_MsgNum2Line(AMX *amx, cell *params)
{
	CAmxMngr mngr(amx, params);
	CDataFolder *folder = GetDataFolder();
	int count;
	cell type;
	cell number;

	if (folder == NULL)
		return -1;
	mngr.GetArgParamNumber(&count);
	if (count < 2)
		return -1;
	mngr.GetRefValue(0, &type, 1);
	mngr.GetRefValue(1, &number, 1);
	return folder->GetLineFromMsgNumber((eFOLDER_ITEM_TYPE)type, number);
}

/*
 * mx_UpdateListStart(folder): the thread reads the list of the folder if it is not in memory; returns 1, 0 if the
 * thread is busy or the argument is missing.
 */
static cell AMX_NATIVE_CALL n_mx_UpdateListStart(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	int count;
	cell type;
	BOOL result = FALSE;

	mngr.GetArgParamNumber(&count);
	if (count < 1)
		return 0;
	mngr.GetRefValue(0, &type, 1);
	if (thread != NULL)
		result = thread->UpdateList((eFOLDER_ITEM_TYPE)type);
	return result;
}

/* mx_SyncFolder(&result): returns 1 and the result if the command of a *Start native has finished, 0 if not. */
static cell AMX_NATIVE_CALL n_mx_SyncFolder(AMX *amx, cell *params)
{
	CThreadFolder *thread = (CThreadFolder *)GetThreadClass(THREAD_FOLDER);
	CAmxMngr mngr(amx, params);
	int count;
	cell *command_result;
	BOOL result = FALSE;

	mngr.GetArgParamNumber(&count);
	if (count < 1)
		return 0;
	mngr.GetAddress(0, &command_result);
	if (thread != NULL)
		result = thread->GetResult(command_result);
	return result;
}

AMX_NATIVE_INFO FuncTable[] = {
	{ "mlModuleCall", n_mlModuleCall },
	{ "mx_Init", n_mx_Init },
	{ "mx_GetAddr2", n_mx_GetAddr2 },
	{ "mx_GetAddrName", n_mx_GetAddrName },
	{ "mx_GetAddrAddr", n_mx_GetAddrAddr },
	{ "mx_CheckAddr", n_mx_CheckAddr },
	{ "mx_SetAddr", n_mx_SetAddr },
	{ "mx_SetAddr2", n_mx_SetAddr2 },
	{ "mx_RemoveAddr", n_mx_RemoveAddr },
	{ "mx_CountAddr", n_mx_CountAddr },
	{ "mx_SetMsgBody", n_mx_SetMsgBody },
	{ "mx_GetMsgBodyBlock", n_mx_GetMsgBodyBlock },
	{ "mx_GetMsgQBodyBlock", n_mx_GetMsgQBodyBlock },
	{ "mx_GetMsgBodyStart", n_mx_GetMsgBodyStart },
	{ "mx_SetMsgBlock", n_mx_SetMsgBlock },
	{ "mx_SetMsgStart", n_mx_SetMsgStart },
	{ "mx_CountMsg", n_mx_CountMsg },
	{ "mx_CountUnread", n_mx_CountUnread },
	{ "mx_RemoveMsgBlock", n_mx_RemoveMsgBlock },
	{ "mx_RemoveMsgStart", n_mx_RemoveMsgStart },
	{ "mx_RefreshSend", n_mx_RefreshSend },
	{ "mx_RefreshRecv", n_mx_RefreshRecv },
	{ "mx_GetPref", n_mx_GetPref },
	{ "mx_GetPrefStr", n_mx_GetPrefStr },
	{ "mx_SetPref", n_mx_SetPref },
	{ "mx_SetPrefStr", n_mx_SetPrefStr },
	{ "mx_DefaultPref", n_mx_DefaultPref },
	{ "mx_SyncRecv", n_mx_SyncRecv },
	{ "mx_SyncRecvError", n_mx_SyncRecvError },
	{ "mx_SyncSend", n_mx_SyncSend },
	{ "mx_SyncSendError", n_mx_SyncSendError },
	{ "mx_SetMsgStatus", n_mx_SetMsgStatus },
	{ "mx_SortMsgBlock", n_mx_SortMsgBlock },
	{ "mx_SortMsgStart", n_mx_SortMsgStart },
	{ "mx_GetMsgOrder", n_mx_GetMsgOrder },
	{ "mx_Restart", n_mx_Restart },
	{ "mx_IsReadySend", n_mx_IsReadySend },
	{ "mx_IsReadyRecv", n_mx_IsReadyRecv },
	{ "mx_SendCancel", n_mx_SendCancel },
	{ "mx_RecvCancel", n_mx_RecvCancel },
	{ "mx_GetMsgFrom", n_mx_GetMsgFrom },
	{ "mx_GetMsgFromAddr", n_mx_GetMsgFromAddr },
	{ "mx_GetMsgFromName", n_mx_GetMsgFromName },
	{ "mx_GetMsgTo", n_mx_GetMsgTo },
	{ "mx_GetMsgToAddr", n_mx_GetMsgToAddr },
	{ "mx_GetMsgToName", n_mx_GetMsgToName },
	{ "mx_GetMsgCc", n_mx_GetMsgCc },
	{ "mx_GetMsgCcAddr", n_mx_GetMsgCcAddr },
	{ "mx_GetMsgCcName", n_mx_GetMsgCcName },
	{ "mx_GetMsgBcc", n_mx_GetMsgBcc },
	{ "mx_GetMsgBccAddr", n_mx_GetMsgBccAddr },
	{ "mx_GetMsgBccName", n_mx_GetMsgBccName },
	{ "mx_GetMsgXMailer", n_mx_GetMsgXMailer },
	{ "mx_GetMsgSubject", n_mx_GetMsgSubject },
	{ "mx_GetMsgDate", n_mx_GetMsgDate },
	{ "mx_GetMsgDateYMD", n_mx_GetMsgDateYMD },
	{ "mx_GetMsgDateYMDHM", n_mx_GetMsgDateYMDHM },
	{ "mx_GetMsgUnread", n_mx_GetMsgUnread },
	{ "mx_GetMsgLock", n_mx_GetMsgLock },
	{ "mx_GetMsgSize", n_mx_GetMsgSize },
	{ "mx_GetMsgReplyTo", n_mx_GetMsgReplyTo },
	{ "mx_IsMultiPart", n_mx_IsMultiPart },
	{ "mx_GetFree", n_mx_GetFree },
	{ "mx_GetInitResult", n_mx_GetInitResult },
	{ "mx_GetNetworkUp", n_mx_GetNetworkUp },
	{ "mx_CheckToCcBcc", n_mx_CheckToCcBcc },
	{ "mx_TrimString", n_mx_TrimString },
	{ "mx_Line2MsgNum", n_mx_Line2MsgNum },
	{ "mx_MsgNum2Line", n_mx_MsgNum2Line },
	{ "mx_UpdateListStart", n_mx_UpdateListStart },
	{ "mx_SyncFolder", n_mx_SyncFolder },
	{ 0, 0 },
};
