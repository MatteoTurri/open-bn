/*
 * The setting and the comparison of CSyncStatus, and the elements of CSyncStatusArray.
 */

#include "syncstatus.h"

CSyncStatus::CSyncStatus()
{
	Init();
}

CSyncStatus::CSyncStatus(CSyncObj *obj, eLOCK_FLAG flag)
{
	Set(obj, flag);
}

CSyncStatus::CSyncStatus(CMutexObj *mutex)
{
	Set(mutex);
}

CSyncStatus::CSyncStatus(CReadWriteLockObj *lock, eLOCK_FLAG flag)
{
	Set(lock, flag);
}

CSyncStatus::CSyncStatus(CCondObj *cond)
{
	Set(cond);
}

CSyncStatus::CSyncStatus(const SYNC_STATUS &status)
{
	Set(status);
}

CSyncStatus::~CSyncStatus()
{}

void CSyncStatus::Init()
{
	obj = NULL;
	flag = LOCK_NONE;
}

CSyncStatusArray::CSyncStatusArray()
{
	Init();
}

CSyncStatusArray::CSyncStatusArray(CSyncObj **objs, eLOCK_FLAG *flags, int count)
{
	Set(objs, flags, count);
}

CSyncStatusArray::CSyncStatusArray(SYNC_STATUS *statuses, int count)
{
	Set(statuses, count);
}

CSyncStatusArray::CSyncStatusArray(const CSyncStatusArray &other)
{
	Set(other);
}

CSyncStatusArray::~CSyncStatusArray()
{
	Delete();
}

void CSyncStatusArray::Init()
{
	Delete();
}

void CSyncStatusArray::Delete()
{
	m_statuses.clear();
}

int CSyncStatusArray::Set(CSyncObj **objs, eLOCK_FLAG *flags, int count)
{
	Init();
	for (int i = 0; i < count; i++)
		Add(objs[i], flags[i]);
	return GetNumber();
}

int CSyncStatusArray::Set(SYNC_STATUS *statuses, int count)
{
	Init();
	for (int i = 0; i < count; i++)
		Add(statuses[i]);
	return GetNumber();
}

int CSyncStatusArray::Set(const CSyncStatusArray &other)
{
	Init();

	int count = other.GetNumber();

	for (int i = 0; i < count; i++)
		Add(other[i]);
	return GetNumber();
}

CSyncStatusArray &CSyncStatusArray::operator+=(const SYNC_STATUS &status)
{
	Add(status);
	return *this;
}

CSyncStatusArray &CSyncStatusArray::operator=(const CSyncStatusArray &other)
{
	Set(other);
	return *this;
}

void CSyncStatus::Set(CSyncObj *obj, eLOCK_FLAG flag)
{
	this->obj = obj;
	this->flag = flag;
}

void CSyncStatus::Set(CMutexObj *mutex)
{
	obj = mutex;
	flag = LOCK_NONE;
}

void CSyncStatus::Set(CReadWriteLockObj *lock, eLOCK_FLAG flag)
{
	obj = lock;
	this->flag = flag;
}

void CSyncStatus::Set(CCondObj *cond)
{
	obj = cond;
	flag = LOCK_NONE;
}

void CSyncStatus::Set(const SYNC_STATUS &status)
{
	obj = status.obj;
	flag = status.flag;
}

/* The flag counts only for a read-write lock. */
static inline BOOL l_IsEqual(const SYNC_STATUS &a, const SYNC_STATUS &b)
{
	if (a.obj->GetSyncObjType() == SYNC_OBJ_READ_WRITE_LOCK)
		return a.obj == b.obj && a.flag == b.flag;
	return a.obj == b.obj;
}

BOOL CSyncStatus::operator==(const SYNC_STATUS &status) const
{
	return l_IsEqual(*this, status);
}

BOOL CSyncStatus::operator!=(const SYNC_STATUS &status) const
{
	return !l_IsEqual(*this, status);
}

int CSyncStatusArray::Add(CSyncObj *obj, eLOCK_FLAG flag)
{
	m_statuses.push_back(CSyncStatus(obj, flag));
	return GetNumber();
}

int CSyncStatusArray::Add(CMutexObj *mutex)
{
	m_statuses.push_back(CSyncStatus(mutex));
	return GetNumber();
}

int CSyncStatusArray::Add(CReadWriteLockObj *lock, eLOCK_FLAG flag)
{
	m_statuses.push_back(CSyncStatus(lock, flag));
	return GetNumber();
}

int CSyncStatusArray::Add(CCondObj *cond)
{
	m_statuses.push_back(CSyncStatus(cond));
	return GetNumber();
}

int CSyncStatusArray::Add(const SYNC_STATUS &status)
{
	m_statuses.push_back(CSyncStatus(status));
	return GetNumber();
}

int CSyncStatusArray::GetNumber() const
{
	return m_statuses.size();
}

const CSyncStatus &CSyncStatusArray::GetSyncStatus(int index) const
{
	return m_statuses[index];
}

CSyncStatus &CSyncStatusArray::GetSyncStatus(int index)
{
	return m_statuses[index];
}

SYNC_STATUS CSyncStatusArray::operator[](int index) const
{
	return m_statuses[index];
}

CSyncStatus &CSyncStatusArray::operator[](int index)
{
	return m_statuses[index];
}
