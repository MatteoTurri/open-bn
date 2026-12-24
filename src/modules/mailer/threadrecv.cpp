/*
 * CThreadRecv: the POP3 session, and the update of the inbox after it.
 */

#pragma implementation

#include "threadrecv.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "data.h"
#include "lib/scepfsd.h"
#include "memcard/scemc.h"
#include "pfs.h"
#include "pop3funcs.h"

extern "C" {
#include "defs.h"
#include "recv.h"
}

#define LOCK_FILE  "lock"
#define LOCK_RETRY 20 /* attempts, one per second */

CThreadRecv::CThreadRecv()
{
	m_read = 0;
	m_current = 0;
	m_readFileNum = 0;
	m_total = -1;
	m_readFileNumTotal = -1;
	m_remainNum = -1;
	m_recvEnable = TRUE;
	m_busy = FALSE;
	m_phase = THREAD_PHASE_NONE;
	m_errorVal = PS_SUCCESS;
}

CThreadRecv::~CThreadRecv()
{}

BOOL CThreadRecv::MainLoop()
{
	if (m_busy == TRUE) {
		Recv();
		m_busy = FALSE;
		m_phase = THREAD_PHASE_NONE;
	}
	return TRUE;
}

int CThreadRecv::GetCount()
{
	return m_read + m_current;
}

int CThreadRecv::GetTotal()
{
	return m_total;
}

int CThreadRecv::GetReadFileNumTotal()
{
	return m_readFileNumTotal;
}

int CThreadRecv::GetReadFileNum()
{
	return m_readFileNum;
}

/* Adds a message to the inbox; returns 0, which makes the session go on. */
int CThreadRecv::CallBack_DropMessage(const char *file, Pop3State *state, void *data)
{
	CThreadRecv *thread = (CThreadRecv *)data;
	CDataFolder *folder = GetDataFolder();

	if (folder == NULL)
		return 0;
	if (folder->AddMsgFile(FOLDER_ITEM_INBOX, (char *)file, FALSE, FALSE, FALSE) < 0)
		thread->m_errorVal = OPERATION_ERROR(thread->m_errorVal);
	PfsSync();
	thread->SetCurrent(0);
	/*
	 * NOTE: bug: a message that was not added counts as received, often without an error, and can be deleted from the
	 * server
	 */
	return 0;
}

/* Returns FALSE to stop. */
int CThreadRecv::CallBack_RecvCallUI(SockInfo *sock, int count, int read_bytes, void *data)
{
	CThreadRecv *thread = (CThreadRecv *)data;

	thread->SetCurrent(read_bytes);
	return thread->m_recvEnable;
}

/* Receives the new messages into the inbox; returns FALSE on error. */
BOOL CThreadRecv::Recv()
{
	Pop3Func funcs[] = POP3_FUNCS;
	BOOL ret = TRUE;

	m_errorVal = PS_SUCCESS;

	CDataFolder *folder = GetDataFolder();

	if (folder == NULL)
		return FALSE;

	PrefsAccount *account = l_GetAccount();

	pop3_set_drop_message_func(CallBack_DropMessage, this);
	recv_set_ui_func(CallBack_RecvCallUI, this);
	if (account == NULL || account->recv_server == NULL) {
		m_errorVal = PS_ERROR;
		return FALSE;
	}

	SockInfo *sock = sock_connect(account->recv_server, account->popport);

	if (sock == NULL) {
		m_errorVal = PS_ERROR;
		return FALSE;
	}

	Pop3State *state = pop3_state_new(account);

	state->sockinfo = sock;
	state->user = s_strdup(account->userid);
	state->pass = s_strdup(GetConfig()->GetPassword(account->passwd));
	state->count = -1;
	state->total_bytes = -1;
	m_phase = THREAD_PHASE_TRANSFER;

	Pop3Phase phase = POP3_GREETING_RECV;

	while (phase >= POP3_GREETING_RECV && phase <= POP3_LOGOUT_RECV) {
		m_readFileNumTotal = state->count;
		m_total = state->total_bytes;
		m_read = state->cur_total_bytes;
		m_readFileNum = state->cur_total_num;
		phase = (Pop3Phase)funcs[phase](sock, state);
	}
	m_phase = THREAD_PHASE_END;
	m_recvEnable = FALSE;

	/* The session goes past a message only if it is received, now or before, or if it is too large. */
	int last = state->error_val != PS_SUCCESS ? state->cur_msg - 1 : state->cur_msg;

	m_remainNum = 0;
	for (int i = 1; i <= last; i++) {
		if (!state->msg[i].received)
			m_remainNum++;
	}
	if (phase == -1 && state->error_val != PS_SUCCESS) {
		ret = FALSE;
		m_errorVal = OPERATION_ERROR(state->error_val);
	}
	sock_close(sock);

	if (m_read + m_current > 0) {
		folder->UpdateHeaderList(FOLDER_ITEM_INBOX, FALSE);
		if (folder->WriteCache(FOLDER_ITEM_INBOX) != 0) {
			ret = FALSE;
			m_errorVal = m_errorVal == PS_SUCCESS ? PS_ERROR : m_errorVal;
			m_errorVal = OPERATION_ERROR(m_errorVal);
		}
		if (folder->WriteMark(FOLDER_ITEM_INBOX) != 0) {
			ret = FALSE;
			m_errorVal = m_errorVal == PS_SUCCESS ? PS_ERROR : m_errorVal;
			m_errorVal = OPERATION_ERROR(m_errorVal);
		}
	}

	BOOL locked = CreateLockFile();

	if (pop3_write_uidl_list(state) != 0) {
		ret = FALSE;
		m_errorVal = m_errorVal == PS_SUCCESS ? PS_ERROR : m_errorVal;
		m_errorVal = OPERATION_ERROR(m_errorVal);
	}
	if (locked == TRUE)
		DeleteLockFile();
	pop3_state_destroy(state);
	pop3_set_drop_message_func(NULL, NULL);
	recv_set_ui_func(NULL, NULL);
	PfsSync();
	return ret;
}

/* Starts to receive; returns FALSE if the thread is already doing it. */
BOOL CThreadRecv::DriveStart()
{
	if (!m_busy) {
		m_read = 0;
		m_current = 0;
		m_readFileNum = 0;
		m_total = -1;
		m_readFileNumTotal = -1;
		m_remainNum = -1;
		m_recvEnable = TRUE;
		m_phase = THREAD_PHASE_CONNECT;
		m_busy = TRUE;
		return TRUE;
	}
	return FALSE;
}

/* Stops the session; returns FALSE if it has already been stopped or has gone through to the end. */
BOOL CThreadRecv::Cancel()
{
	if (m_recvEnable) {
		m_recvEnable = FALSE;
		return TRUE;
	}
	return FALSE;
}

BOOL CThreadRecv::SetCurrent(int bytes)
{
	m_current = bytes;
	return TRUE;
}

BOOL CThreadRecv::SetRead(int bytes)
{
	m_read = bytes;
	m_current = 0;
	return TRUE;
}

/* Creates the file, waiting while it exists; after LOCK_RETRY attempts deletes it and returns FALSE. */
BOOL CThreadRecv::CreateLockFile()
{
	char path[PATH_SIZE];
	const char *prefix = PfsGetPrefix();

	if (prefix == NULL)
		return FALSE;
	sprintf(path, "%s%s/%s/%s/%s", prefix, HOME_DIR, RC_DIR, UIDL_DIR, LOCK_FILE);
	for (int i = 0; i < LOCK_RETRY; i++) {
		int fd = scepfsOpen(path, SCE_CREAT | SCE_EXCL, 0777);

		if (fd != -EEXIST) {
			if (fd >= 0)
				scepfsClose(fd);
			return TRUE;
		}
		sleep(1);
	}
	DeleteLockFile();
	return FALSE;
}

BOOL CThreadRecv::DeleteLockFile()
{
	char path[PATH_SIZE];
	const char *prefix = PfsGetPrefix();

	if (prefix == NULL)
		return FALSE;
	sprintf(path, "%s%s/%s/%s/%s", prefix, HOME_DIR, RC_DIR, UIDL_DIR, LOCK_FILE);
	scepfsRemove(path);
	return TRUE;
}
