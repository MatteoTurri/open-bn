/*
 * CSyncObj: the interface of the synchronization objects.
 */

#ifndef MAILER_SYNCBASE_H
#define MAILER_SYNCBASE_H

#include <pthread.h>
#include <time.h>

/* How a read-write lock is taken; the other objects ignore it. */
enum eLOCK_FLAG {
	LOCK_NONE = -1
};

/* Which of the threads that wait for a condition are woken; the other objects ignore it. */
enum eUNLOCK_FLAG {
	UNLOCK_NONE = -1,
	UNLOCK_SIGNAL = 0, /* one of them */
	UNLOCK_BROADCAST = 1 /* all of them */
};

/* The result of the functions of the synchronization objects. */
enum {
	SYNC_ERROR = -1,
	SYNC_OK = 0,
	SYNC_BUSY = 1 /* the object is locked, or the time is over */
};

enum eSYNC_OBJ_TYPE {
	SYNC_OBJ_MUTEX = 0,
	SYNC_OBJ_READ_WRITE_LOCK = 1,
	SYNC_OBJ_COND = 2
};

class CSyncObj {
public:
	virtual void *GetSyncObj() = 0;
	virtual ~CSyncObj() {}
	virtual int Lock(eLOCK_FLAG flag = LOCK_NONE) = 0;
	virtual int TryLock(eLOCK_FLAG flag = LOCK_NONE) = 0;
	virtual int TimeLock(const struct timespec *time, eLOCK_FLAG flag = LOCK_NONE) = 0;
	virtual int UnLock(eUNLOCK_FLAG flag = UNLOCK_NONE) = 0;
	virtual eSYNC_OBJ_TYPE GetSyncObjType() const = 0;
};

#endif
