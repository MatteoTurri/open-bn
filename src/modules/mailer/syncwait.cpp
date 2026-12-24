/*
 * CSyncWait: the objects are locked in the order of the list, and released together when one of them fails.
 */

#include "syncwait.h"

CSyncWait::CSyncWait(CSyncObj **objs, eLOCK_FLAG *flags, int count)
{
	m_locked = NULL;
	m_statuses.Set(objs, flags, count);
	Init();
}

CSyncWait::CSyncWait(SYNC_STATUS *statuses, int count)
{
	m_locked = NULL;
	m_statuses.Set(statuses, count);
	Init();
}

CSyncWait::CSyncWait(const CSyncStatusArray &statuses)
{
	m_locked = NULL;
	m_statuses.Set(statuses);
	Init();
}

CSyncWait::~CSyncWait()
{
	Delete();
}

/* Returns FALSE if the list is empty. */
BOOL CSyncWait::Init()
{
	if (m_locked == NULL) {
		if (m_statuses.GetNumber() > 0) {
			m_locked = new BOOL[m_statuses.GetNumber()];
			for (int i = 0; i < m_statuses.GetNumber(); i++)
				m_locked[i] = FALSE;
		}
	}
	return m_locked != NULL;
}

void CSyncWait::Delete()
{
	UnLock(UNLOCK_BROADCAST);
	if (m_locked != NULL) {
		delete[] m_locked;
		m_locked = NULL;
	}
}

int CSyncWait::Lock()
{
	int ret = SYNC_OK;

	for (int i = 0; i < m_statuses.GetNumber(); i++) {
		ret = m_statuses[i].obj->Lock(m_statuses[i].flag);
		if (ret != SYNC_OK) {
			UnLock(UNLOCK_BROADCAST);
			break;
		}
		m_locked[i] = TRUE;
	}
	return ret;
}

/* If an object is busy, the ones before it stay locked and the next call goes on from there. */
int CSyncWait::TryLock()
{
	int ret = SYNC_OK;

	for (int i = 0; i < m_statuses.GetNumber(); i++) {
		if (m_locked[i] == TRUE)
			continue;
		ret = m_statuses[i].obj->TryLock(m_statuses[i].flag);
		if (ret == SYNC_OK) {
			m_locked[i] = TRUE;
		} else if (ret == SYNC_BUSY) {
			break;
		} else {
			UnLock(UNLOCK_BROADCAST);
			break;
		}
	}
	return ret;
}

int CSyncWait::UnLock(eUNLOCK_FLAG flag)
{
	for (int i = 0; i < m_statuses.GetNumber(); i++) {
		if (m_locked[i] == TRUE) {
			m_statuses[i].obj->UnLock(flag);
			m_locked[i] = FALSE;
		}
	}
	return SYNC_OK;
}

/* Returns whether this object has locked the element index, or all of them if index is negative. */
BOOL CSyncWait::IsLock(int index) const
{
	if (index < 0) {
		for (index = 0; index < m_statuses.GetNumber(); index++) {
			if (m_locked[index] != TRUE)
				return FALSE;
		}
		return TRUE;
	}
	if (index < m_statuses.GetNumber())
		return m_locked[index];
	return FALSE;
}
