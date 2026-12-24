/*
 * CSyncStatus, a synchronization object with the flag to lock it with, and CSyncStatusArray, a list of them.
 */

#ifndef MAILER_SYNCSTATUS_H
#define MAILER_SYNCSTATUS_H

#include <vector>
#include "bool.h"
#include "syncobj.h"

struct SYNC_STATUS {
	/* 0x00 */ CSyncObj *obj;
	/* 0x04 */ eLOCK_FLAG flag;
}; /* size = 0x08 */

class CSyncStatus : public SYNC_STATUS {
public:
	CSyncStatus();
	CSyncStatus(CSyncObj *obj, eLOCK_FLAG flag);
	CSyncStatus(CMutexObj *mutex);
	CSyncStatus(CReadWriteLockObj *lock, eLOCK_FLAG flag);
	CSyncStatus(CCondObj *cond);
	CSyncStatus(const SYNC_STATUS &status);
	virtual ~CSyncStatus();

	void Init();
	void Set(CSyncObj *obj, eLOCK_FLAG flag);
	void Set(CMutexObj *mutex);
	void Set(CReadWriteLockObj *lock, eLOCK_FLAG flag);
	void Set(CCondObj *cond);
	void Set(const SYNC_STATUS &status);

	BOOL operator==(const SYNC_STATUS &status) const;
	BOOL operator!=(const SYNC_STATUS &status) const;
}; /* size = 0x0C, with the pointer to the virtual functions at 0x08 */

class CSyncStatusArray {
public:
	CSyncStatusArray();
	CSyncStatusArray(CSyncObj **objs, eLOCK_FLAG *flags, int count);
	CSyncStatusArray(SYNC_STATUS *statuses, int count);
	CSyncStatusArray(const CSyncStatusArray &other);
	virtual ~CSyncStatusArray();

	void Init();
	void Delete();

	/* These replace the elements, and return their number. */
	int Set(CSyncObj **objs, eLOCK_FLAG *flags, int count);
	int Set(SYNC_STATUS *statuses, int count);
	int Set(const CSyncStatusArray &other);

	CSyncStatusArray &operator+=(const SYNC_STATUS &status);
	CSyncStatusArray &operator=(const CSyncStatusArray &other);

	/* These add an element at the end, and return the number of elements. */
	int Add(CSyncObj *obj, eLOCK_FLAG flag);
	int Add(CMutexObj *mutex);
	int Add(CReadWriteLockObj *lock, eLOCK_FLAG flag);
	int Add(CCondObj *cond);
	int Add(const SYNC_STATUS &status);

	int GetNumber() const;
	const CSyncStatus &GetSyncStatus(int index) const;
	CSyncStatus &GetSyncStatus(int index);
	SYNC_STATUS operator[](int index) const;
	CSyncStatus &operator[](int index);

private:
	/* 0x00 */ vector<CSyncStatus> m_statuses;
}; /* size = 0x10, with the pointer to the virtual functions at 0x0C */

#endif
