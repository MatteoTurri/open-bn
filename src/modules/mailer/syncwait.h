/*
 * CSyncWait: a list of synchronization objects that are locked together.
 */

#ifndef MAILER_SYNCWAIT_H
#define MAILER_SYNCWAIT_H

#include "syncstatus.h"

class CSyncWait {
public:
	CSyncWait(CSyncObj **objs, eLOCK_FLAG *flags, int count);
	CSyncWait(SYNC_STATUS *statuses, int count);
	CSyncWait(const CSyncStatusArray &statuses);
	virtual ~CSyncWait();

	/* These return a SYNC_* value. */
	int Lock();
	int TryLock();
	int UnLock(eUNLOCK_FLAG flag = UNLOCK_NONE);

	BOOL IsLock(int index = -1) const;

private:
	BOOL Init();
	void Delete();

	/* 0x00 */ CSyncStatusArray m_statuses;
	/* 0x10 */ BOOL *m_locked; /* for each element, whether this object has locked it */
}; /* size = 0x18, with the pointer to the virtual functions at 0x14 */

#endif
