/*
 * The synchronization objects: CMutexObj, CReadWriteLockObj and CCondObj.
 */

#ifndef MAILER_SYNCOBJ_H
#define MAILER_SYNCOBJ_H

#include <map>
#include "bool.h"
#include "syncbase.h"

class CMutexObj : public CSyncObj {
public:
	CMutexObj(pthread_mutexattr_t *attr = NULL);
	virtual ~CMutexObj();
	virtual int Lock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TryLock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TimeLock(const struct timespec *time, eLOCK_FLAG flag = LOCK_NONE);
	virtual int UnLock(eUNLOCK_FLAG flag = UNLOCK_NONE);
	virtual void *GetSyncObj();
	virtual eSYNC_OBJ_TYPE GetSyncObjType() const;

private:
	/* 0x04 */ pthread_mutex_t m_mutex;
}; /* size = 0x1C */

/* A read-write lock. Not implemented: every operation fails. */
class CReadWriteLockObj : public CSyncObj {
public:
	CReadWriteLockObj(int *attr = NULL);
	virtual ~CReadWriteLockObj();
	virtual int Lock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TryLock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TimeLock(const struct timespec *time, eLOCK_FLAG flag = LOCK_NONE);
	virtual int UnLock(eUNLOCK_FLAG flag = UNLOCK_NONE);
	virtual void *GetSyncObj();
	virtual eSYNC_OBJ_TYPE GetSyncObjType() const;

private:
	/* 0x04 */ int m_lock;
}; /* size = 0x08 */

/* A condition. Lock waits for it, with a mutex that belongs to the calling thread, and UnLock wakes the threads. */
class CCondObj : public CSyncObj {
public:
	CCondObj(pthread_condattr_t *attr = NULL);
	virtual ~CCondObj();
	virtual int Lock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TryLock(eLOCK_FLAG flag = LOCK_NONE);
	virtual int TimeLock(const struct timespec *time, eLOCK_FLAG flag = LOCK_NONE);
	virtual int UnLock(eUNLOCK_FLAG flag = UNLOCK_NONE);
	virtual void *GetSyncObj();
	virtual eSYNC_OBJ_TYPE GetSyncObjType() const;

private:
	/* The callers of these hold m_mapMutex. */
	void Inter_ClearMapMutexObjPtr();
	CMutexObj *Inter_AddMapMutexObjPtr();
	BOOL Inter_DelMapMutexObjPtr();

	/* 0x04 */ pthread_cond_t m_cond;
	/* 0x10 */ CMutexObj m_mapMutex;
	/* 0x2C */ map<pthread_t, CMutexObj *> m_mutexes; /* the mutex of each waiting thread */
}; /* size = 0x38 */

#endif
