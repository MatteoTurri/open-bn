/*
 * The synchronization objects over the POSIX threads.
 */

#include "syncobj.h"
#include <errno.h>

CMutexObj::CMutexObj(pthread_mutexattr_t *attr)
{
	pthread_mutex_init(&m_mutex, attr);
}

/* If the mutex is locked, waits until it is free. */
CMutexObj::~CMutexObj()
{
	int ret = pthread_mutex_destroy(&m_mutex);

	if (ret != 0) {
		if (ret == EBUSY) {
			Lock();
			UnLock();
			pthread_mutex_destroy(&m_mutex);
		}
	}
}

int CMutexObj::Lock(eLOCK_FLAG flag)
{
	int ret = pthread_mutex_lock(&m_mutex);

	if (ret != 0)
		return ret == EDEADLK ? SYNC_BUSY : SYNC_ERROR;
	return SYNC_OK;
}

int CMutexObj::TryLock(eLOCK_FLAG flag)
{
	int ret = pthread_mutex_trylock(&m_mutex);

	if (ret != 0) {
		if (ret == EBUSY)
			return SYNC_BUSY;
		if (ret == EDEADLK)
			return SYNC_BUSY;
		return SYNC_ERROR;
	}
	return SYNC_OK;
}

/* Not implemented: fails. */
int CMutexObj::TimeLock(const struct timespec *time, eLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

int CMutexObj::UnLock(eUNLOCK_FLAG flag)
{
	if (pthread_mutex_unlock(&m_mutex) == 0)
		return SYNC_OK;
	return SYNC_ERROR;
}

CReadWriteLockObj::CReadWriteLockObj(int *attr)
{}

CReadWriteLockObj::~CReadWriteLockObj()
{}

int CReadWriteLockObj::Lock(eLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

int CReadWriteLockObj::TryLock(eLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

int CReadWriteLockObj::TimeLock(const struct timespec *time, eLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

int CReadWriteLockObj::UnLock(eUNLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

CCondObj::CCondObj(pthread_condattr_t *attr)
{
	if (m_mapMutex.Lock() == SYNC_OK) {
		Inter_ClearMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
	pthread_cond_init(&m_cond, attr);
}

/* If threads wait for the condition, wakes them first. */
CCondObj::~CCondObj()
{
	int ret = pthread_cond_destroy(&m_cond);

	if (ret != 0) {
		if (ret == EBUSY) {
			UnLock(UNLOCK_BROADCAST);
			pthread_cond_destroy(&m_cond);
		}
	}
	if (m_mapMutex.Lock() == SYNC_OK) {
		Inter_ClearMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
}

void CCondObj::Inter_ClearMapMutexObjPtr()
{
	map<pthread_t, CMutexObj *>::iterator it;

	for (it = m_mutexes.begin(); it != m_mutexes.end(); it++)
		delete (*it).second;
	m_mutexes.clear();
}

/* Gives the calling thread a mutex, locked, and returns it; NULL if the thread already has one or on error. */
CMutexObj *CCondObj::Inter_AddMapMutexObjPtr()
{
	CMutexObj *mutex = NULL;
	pair<map<pthread_t, CMutexObj *>::iterator, bool> result;
	pthread_t self = pthread_self();
	BOOL found = m_mutexes.find(self) != m_mutexes.end();

	if (!found) {
		mutex = new CMutexObj;
		if (mutex->Lock() == SYNC_OK) {
			result = m_mutexes.insert(pair<const pthread_t, CMutexObj *>(self, mutex));
			if (result.second == true)
				return (*result.first).second;
		}
	}
	delete mutex;
	return NULL;
}

/* Unlocks and deletes the mutex of the calling thread. Returns FALSE if it has none. */
BOOL CCondObj::Inter_DelMapMutexObjPtr()
{
	pthread_t self = pthread_self();
	map<pthread_t, CMutexObj *>::iterator it;

	if ((it = m_mutexes.find(self)) == m_mutexes.end())
		return FALSE;

	CMutexObj *mutex = (*it).second;

	if (mutex != NULL) {
		mutex->UnLock();
		delete mutex;
	}
	m_mutexes.erase(it);
	return TRUE;
}

int CCondObj::Lock(eLOCK_FLAG flag)
{
	CMutexObj *mutex = NULL;

	if (m_mapMutex.Lock() == SYNC_OK) {
		mutex = Inter_AddMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
	if (mutex == NULL)
		return SYNC_ERROR;

	int ret = pthread_cond_wait(&m_cond, (pthread_mutex_t *)mutex->GetSyncObj());

	if (m_mapMutex.Lock() == SYNC_OK) {
		Inter_DelMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
	if (ret == 0)
		return SYNC_OK;
	return SYNC_ERROR;
}

/* Not implemented: fails. */
int CCondObj::TryLock(eLOCK_FLAG flag)
{
	return SYNC_ERROR;
}

int CCondObj::TimeLock(const struct timespec *time, eLOCK_FLAG flag)
{
	CMutexObj *mutex = NULL;

	if (m_mapMutex.Lock() == SYNC_OK) {
		mutex = Inter_AddMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
	if (mutex == NULL)
		return SYNC_ERROR;

	int ret = pthread_cond_timedwait(&m_cond, (pthread_mutex_t *)mutex->GetSyncObj(), time);

	if (m_mapMutex.Lock() == SYNC_OK) {
		Inter_DelMapMutexObjPtr();
		m_mapMutex.UnLock();
	}
	if (ret != 0) {
		if (ret == ETIMEDOUT)
			return SYNC_BUSY;
		return SYNC_ERROR;
	}
	return SYNC_OK;
}

int CCondObj::UnLock(eUNLOCK_FLAG flag)
{
	int ret;

	if (flag == UNLOCK_SIGNAL)
		ret = pthread_cond_signal(&m_cond);
	else if (flag == UNLOCK_BROADCAST)
		ret = pthread_cond_broadcast(&m_cond);
	else
		return SYNC_ERROR;
	if (ret == 0)
		return SYNC_OK;
	return SYNC_ERROR;
}

void *CMutexObj::GetSyncObj()
{
	return &m_mutex;
}

eSYNC_OBJ_TYPE CMutexObj::GetSyncObjType() const
{
	return SYNC_OBJ_MUTEX;
}

void *CReadWriteLockObj::GetSyncObj()
{
	return &m_lock;
}

eSYNC_OBJ_TYPE CReadWriteLockObj::GetSyncObjType() const
{
	return SYNC_OBJ_READ_WRITE_LOCK;
}

void *CCondObj::GetSyncObj()
{
	return &m_cond;
}

eSYNC_OBJ_TYPE CCondObj::GetSyncObjType() const
{
	return SYNC_OBJ_COND;
}
