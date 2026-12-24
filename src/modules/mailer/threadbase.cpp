/*
 * CThreadBase: the handle of the thread that created the object.
 */

#include "threadbase.h"

CThreadBase::CThreadBase()
{
	m_handle = pthread_self();
}

CThreadBase::~CThreadBase()
{}

pthread_t CThreadBase::GetThreadHandleSelf() const
{
	return m_handle;
}
