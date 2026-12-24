/*
 * CThreadSend: the sending of the queue, and the POP3 login that some servers want before it.
 */

#pragma implementation

#include "threadsend.h"
#include <errno.h>
#include <unistd.h>
#include "data.h"
#include "pfs.h"
#include "pop3funcs.h"

extern "C" {
#include "recv.h"
#include "send.h"
}

#define AUTH_INTERVAL 300000 /* microseconds from the POP3 login to the sending */

CThreadSend::CThreadSend()
{
	m_current = 0;
	m_sent = 0;
	m_total = 0;
	m_sendFileNum = 0;
	m_sendFileNumTotal = 0;
	m_lastMsgNum = -1;
	m_sendEnable = TRUE;
	m_busy = FALSE;
	m_phase = THREAD_PHASE_NONE;
	m_errorVal = PS_SUCCESS;
}

CThreadSend::~CThreadSend()
{}

BOOL CThreadSend::MainLoop()
{
	if (m_busy) {
		PrefsAccount *account = l_GetAccount();

		if (account != NULL && account->pop_before_smtp == TRUE) {
			if (!Pop3Auth()) {
				m_busy = FALSE;
				m_phase = THREAD_PHASE_NONE;
				return TRUE;
			}
			usleep(AUTH_INTERVAL);
		}
		Send();
		m_busy = FALSE;
		m_phase = THREAD_PHASE_NONE;
	}
	return TRUE;
}

int CThreadSend::GetCount()
{
	return m_sent + m_current;
}

int CThreadSend::GetTotal()
{
	return m_total;
}

int CThreadSend::GetSendFileNumTotal()
{
	return m_sendFileNumTotal;
}

int CThreadSend::GetSendFileNum()
{
	return m_sendFileNum;
}

/* Returns FALSE to stop. */
int CThreadSend::CallBack_SendCallUI(Session *session, SMTPPhase phase)
{
	CThreadSend *thread = (CThreadSend *)session->data;

	if (phase == SMTP_SEND_DATA)
		thread->SetCurrent(SMTP_SESSION(session)->sent_bytes);
	return thread->m_sendEnable;
}

/* Nothing to do: the login does not receive messages. */
int CThreadSend::CallBack_Pop3AuthCallUI(SockInfo *sock, int count, int read_bytes, void *data)
{
	return 0;
}

/* Sends the messages and moves them to the sent mail; returns FALSE on error. */
BOOL CThreadSend::Send()
{
	char path[1024];
	vector<int> sent;
	int *sizes;
	int i;
	BOOL ret = TRUE;

	CDataFolder *folder = GetDataFolder();

	if (folder == NULL)
		return FALSE;

	if (m_numbers.size() == 0) {
		m_sendFileNumTotal = folder->GetMsgMax(FOLDER_ITEM_QUEUE);
		if (m_sendFileNumTotal < 0)
			return FALSE;
		if (m_sendFileNumTotal == 0)
			return TRUE;
		m_numbers.clear();
		for (i = 0; i < m_sendFileNumTotal; i++) {
			MsgInfo *info = folder->GetMsgInfo(FOLDER_ITEM_QUEUE, i);

			if (info != NULL) {
				m_numbers.push_back(info->msgnum);
				procmsg_msginfo_free(info);
			}
		}
	} else {
		m_sendFileNumTotal = m_numbers.size();
	}

	m_total = 0;
	sizes = new int[m_sendFileNumTotal];
	for (i = 0; i < m_sendFileNumTotal; i++) { /* NOTE: bug: past the end if a message above could not be read */
		/* NOTE: bug: the size is not set if the folders are in use */
		folder->GetMsgSizeFromMsgNumber(FOLDER_ITEM_QUEUE, m_numbers[i], &sizes[i]);
		m_total += sizes[i];
	}

	send_set_ui_func((SessionUIFunc)CallBack_SendCallUI, this);
	sent.clear();
	m_phase = THREAD_PHASE_TRANSFER;
	for (i = 0; i < m_sendFileNumTotal; i++) {
		folder->GetLineFromMsgNumber(FOLDER_ITEM_QUEUE, m_numbers[i]); /* redundant as written */
		/* NOTE: bug: if this fails, path is still that of the message before, which is sent again */
		folder->GetMsgPathFromMsgNumber(FOLDER_ITEM_QUEUE, m_numbers[i], path, sizeof(path));
		m_current = 0;

		int result = send_message_queue(path);

		if (result == SEND_ERROR) {
			m_errorVal = OPERATION_ERROR(result);
			ret = FALSE;
			m_lastMsgNum = m_numbers[i];
			break;
		} else if (result == SEND_CANCELED) {
			m_errorVal = OPERATION_ERROR(result);
			ret = FALSE;
			m_lastMsgNum = m_numbers[i];
			break;
		}
		sent.push_back(m_numbers[i]);
		m_sent += sizes[i];
		m_sendFileNum++;
	}
	m_phase = THREAD_PHASE_END;
	m_sendEnable = FALSE;
	m_current = 0;
	send_set_ui_func(NULL, NULL);
	delete[] sizes;

	int count = sent.size();

	for (i = 0; i < count; i++) {
		int number = folder->MoveMsgQueue2Out(sent[i], FALSE, FALSE);

		/* NOTE: bug: 0, the folders are in use, is not taken as an error: the message stays in the queue */
		if (number < 0) {
			m_errorVal = OPERATION_ERROR(SEND_ERROR);
			ret = FALSE;
			m_lastMsgNum = sent[i];
			break;
		}
		m_lastMsgNum = number; /* NOTE: bug: replaces the number of a message that could not be sent */
	}
	folder->UpdateHeaderList(FOLDER_ITEM_OUTBOX, TRUE);
	folder->UpdateHeaderList(FOLDER_ITEM_QUEUE, TRUE);
	if (folder->WriteCache(FOLDER_ITEM_OUTBOX) != 0) {
		ret = FALSE;
		m_errorVal = OPERATION_ERROR(SEND_ERROR);
	}
	if (folder->WriteMark(FOLDER_ITEM_OUTBOX) != 0) {
		ret = FALSE;
		m_errorVal = OPERATION_ERROR(SEND_ERROR);
	}
	if (folder->WriteCache(FOLDER_ITEM_QUEUE) != 0) {
		ret = FALSE;
		m_errorVal = OPERATION_ERROR(SEND_ERROR);
	}
	if (folder->WriteMark(FOLDER_ITEM_QUEUE) != 0) {
		ret = FALSE;
		m_errorVal = OPERATION_ERROR(SEND_ERROR);
	}
	PfsSync();
	return ret;
}

/*
 * Starts to send the messages with these numbers, or the whole queue if there are none; returns FALSE if the thread is
 * already sending.
 */
BOOL CThreadSend::DriveStart(vector<int> numbers)
{
	if (!m_busy) {
		m_sent = 0;
		m_total = 0;
		m_current = 0;
		m_sendFileNum = 0;
		m_sendFileNumTotal = 0;
		m_errorVal = PS_SUCCESS;
		m_lastMsgNum = -1;
		m_phase = THREAD_PHASE_CONNECT;
		m_sendEnable = TRUE;
		m_numbers = numbers;
		m_busy = TRUE;
		return TRUE;
	}
	return FALSE;
}

/* Stops the sending; returns FALSE if it has already been stopped or has gone through to the end. */
BOOL CThreadSend::Cancel()
{
	if (m_sendEnable) {
		m_sendEnable = FALSE;
		return TRUE;
	}
	return FALSE;
}

BOOL CThreadSend::SetCurrent(int bytes)
{
	m_current = bytes;
	return TRUE;
}

/* Logs in to the POP3 server and out, for the SMTP servers that ask for it before sending. */
BOOL CThreadSend::Pop3Auth()
{
	Pop3Func funcs[] = POP3_FUNCS;
	BOOL ret = TRUE;
	PrefsAccount *account = l_GetAccount();

	if (account == NULL)
		return FALSE;
	recv_set_ui_func(CallBack_Pop3AuthCallUI, this);
	if (account->recv_server == NULL) {
		m_errorVal = SEND_ERROR;
		return FALSE;
	}

	SockInfo *sock = sock_connect(account->recv_server, account->popport);

	if (sock == NULL) {
		m_errorVal = SEND_ERROR;
		return FALSE;
	}

	Pop3State *state = pop3_state_new(account);

	state->sockinfo = sock;
	state->user = s_strdup(account->userid);
	state->pass = s_strdup(GetConfig()->GetPassword(account->passwd));

	Pop3Phase phase = POP3_GREETING_RECV;

	while (phase >= POP3_GREETING_RECV && phase <= POP3_LOGOUT_RECV) {
		phase = (Pop3Phase)funcs[phase](sock, state);
		if (phase == POP3_GETRANGE_STAT_SEND) /* logged in */
			phase = POP3_LOGOUT_SEND;
	}
	if (phase == -1 && state->error_val != PS_SUCCESS) {
		ret = FALSE;
		m_errorVal = state->error_val;
	}
	sock_close(sock);
	pop3_state_destroy(state);
	recv_set_ui_func(NULL, NULL);
	return ret;
}
