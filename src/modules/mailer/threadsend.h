/*
 * CThreadSend: the thread that sends the mail of the queue with SMTP.
 */

#ifndef MAILER_THREADSEND_H
#define MAILER_THREADSEND_H

#pragma interface

#include <vector>
#include "threadbase.h"

extern "C" {
#include "send.h"
#include "smtp.h"
}

class CThreadSend : public CThreadBase {
public:
	CThreadSend();
	virtual ~CThreadSend();
	virtual BOOL MainLoop();

	/* The progress, in bytes. */
	int GetCount();
	int GetTotal();
	/* The progress, in messages. */
	int GetSendFileNumTotal();
	int GetSendFileNum();

	/* The functions that libscemail calls; session->data and data are the CThreadSend. */
	static int CallBack_SendCallUI(Session *session, SMTPPhase phase);
	static int CallBack_Pop3AuthCallUI(SockInfo *sock, int count, int read_bytes, void *data);

	BOOL Send();
	BOOL DriveStart(vector<int> numbers);
	BOOL Cancel();
	BOOL SetCurrent(int bytes);
	BOOL Pop3Auth();
	BOOL IsBusy() { return m_busy; }
	eTHREAD_PHASE GetThreadPhase() { return m_phase; }
	BOOL IsSendEnable() { return m_sendEnable; }
	int GetErrorVal() { return m_errorVal; }
	/* The number in the sent mail of the last message, or in the queue of the one that failed; -1 if none. */
	int GetLastMsgNum() { return m_lastMsgNum; }
	virtual eTHREAD_TYPE GetThreadTypeSelf() const { return THREAD_SEND; }

private:
	/* 0x08 */ int m_current; /* bytes sent of the current message */
	/* 0x0C */ int m_sent;    /* bytes of the messages already sent */
	/* 0x10 */ int m_total;
	/* 0x14 */ int m_sendFileNum;
	/* 0x18 */ int m_sendFileNumTotal;
	/* 0x1C */ int m_lastMsgNum;
	/* 0x20 */ BOOL m_sendEnable; /* cleared to stop */
	/* 0x24 */ BOOL m_busy;
	/* 0x28 */ eTHREAD_PHASE m_phase;
	/* 0x2C */ int m_errorVal; /* PS_SUCCESS, SEND_* of send.h, another PS_* of pop.h, or ENOSPC */
	/* 0x30 */ vector<int> m_numbers;
}; /* size = 0x3C */

#endif
