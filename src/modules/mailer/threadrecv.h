/*
 * CThreadRecv: the thread that receives the mail of the account with POP3.
 */

#ifndef MAILER_THREADRECV_H
#define MAILER_THREADRECV_H

#pragma interface

#include "threadbase.h"

extern "C" {
#include "pop.h"
}

class CThreadRecv : public CThreadBase {
public:
	CThreadRecv();
	virtual ~CThreadRecv();
	virtual BOOL MainLoop();

	/* The progress, in bytes. The total is -1 until it is known. */
	int GetCount();
	int GetTotal();
	/* The progress, in messages. The total is -1 until it is known. */
	int GetReadFileNumTotal();
	int GetReadFileNum();

	/* The functions that libscemail calls; data is the CThreadRecv. */
	static int CallBack_DropMessage(const char *file, Pop3State *state, void *data);
	static int CallBack_RecvCallUI(SockInfo *sock, int count, int read_bytes, void *data);

	BOOL Recv();
	BOOL DriveStart();
	BOOL Cancel();
	BOOL SetCurrent(int bytes);
	BOOL SetRead(int bytes);
	/* The lock file of the list of the messages already received. */
	BOOL CreateLockFile();
	BOOL DeleteLockFile();
	BOOL IsBusy() { return m_busy; }
	eTHREAD_PHASE GetThreadPhase() { return m_phase; }
	BOOL IsRecvEnable() { return m_recvEnable; }
	/* The number of messages left on the server because they are too large, -1 until the session is over. */
	int GetRemainNum() { return m_remainNum; }
	int GetErrorVal() { return m_errorVal; }
	virtual eTHREAD_TYPE GetThreadTypeSelf() const { return THREAD_RECV; }

private:
	/* 0x08 */ int m_current; /* bytes received of the current message */
	/* 0x0C */ int m_read;    /* bytes of the messages already received or skipped */
	/* 0x10 */ int m_total;
	/* 0x14 */ int m_readFileNum;
	/* 0x18 */ int m_readFileNumTotal;
	/* 0x1C */ int m_remainNum;
	/* 0x20 */ BOOL m_recvEnable; /* cleared to stop */
	/* 0x24 */ BOOL m_busy;
	/* 0x28 */ eTHREAD_PHASE m_phase;
	/* 0x2C */ int m_errorVal; /* PS_* of pop.h, or ENOSPC */
}; /* size = 0x30 */

#endif
