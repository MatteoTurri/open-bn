/*
 * CThreadBase: the base of the objects that do the work of the threads of the mailer.
 */

#ifndef MAILER_THREADBASE_H
#define MAILER_THREADBASE_H

#include <errno.h>
#include <pthread.h>
#include "bool.h"

/* The error of a thread after an operation that failed: ENOSPC if the disk is full. */
#define OPERATION_ERROR(error) (errno == ENOSPC ? ENOSPC : (error))

enum eTHREAD_TYPE {
	THREAD_SEND = 0,
	THREAD_RECV = 1,
	THREAD_FOLDER = 2,
	THREAD_MAX
};

/* What the threads that use the network are doing. */
enum eTHREAD_PHASE {
	THREAD_PHASE_NONE = 0,
	THREAD_PHASE_CONNECT = 1,
	THREAD_PHASE_TRANSFER = 2,
	THREAD_PHASE_END = 3 /* update of the folders */
};

class CThreadBase {
public:
	CThreadBase(); /* called by the thread itself */
	virtual ~CThreadBase();

	/* Runs the command that waits, if there is one. The thread calls it until it returns FALSE. */
	virtual BOOL MainLoop() = 0;
	virtual eTHREAD_TYPE GetThreadTypeSelf() const = 0;

	pthread_t GetThreadHandleSelf() const;

private:
	/* 0x00 */ pthread_t m_handle;
}; /* size = 0x08, with the pointer to the virtual functions at 0x04 */

#endif
