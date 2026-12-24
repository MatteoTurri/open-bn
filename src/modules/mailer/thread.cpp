/*
 * Creation and end of the threads.
 */

#include "thread.h"
#include <unistd.h>
#include "syncwait.h"
#include "threadfolder.h"
#include "threadrecv.h"
#include "threadsend.h"

#define THREAD_INTERVAL 1000 /* microseconds between two calls of MainLoop, or two looks at the states */

enum eTHREAD_STATE {
	THREAD_STATE_ERROR = -1,
	THREAD_STATE_NONE = 0,
	THREAD_STATE_RUN = 1
};

struct THREAD_INFO {
	/* 0x00 */ pthread_t handle;
	/* 0x04 */ CMutexObj *mutex; /* held by the thread while it runs */
	/* 0x08 */ eTHREAD_STATE state;
}; /* size = 0x0C */

static CThreadSend *s_pThreadSend = NULL;
static CThreadRecv *s_pThreadRecv = NULL;
static CThreadFolder *s_pThreadFolder = NULL;
static THREAD_INFO s_sendInfo = { 0, NULL, THREAD_STATE_NONE };
static THREAD_INFO s_recvInfo = { 0, NULL, THREAD_STATE_NONE };
static THREAD_INFO s_folderInfo = { 0, NULL, THREAD_STATE_NONE };

/* The mutexes of the three threads. ThreadCreate holds them until all the threads have started. */
static CSyncWait *s_pThreadWait = NULL;
/* The threads end when it is not THREAD_STATE_RUN. */
static eTHREAD_STATE s_eThreadState = THREAD_STATE_NONE;

static BOOL l_InitInfo(THREAD_INFO *info);
static BOOL l_DeleteInfo(THREAD_INFO *info);
static void *l_SendMain(void *arg);
static void *l_RecvMain(void *arg);
static void *l_FolderMain(void *arg);
static int l_RunThread(CThreadBase *thread);

/* Starts the three threads; returns FALSE on error. */
BOOL ThreadCreate()
{
	CSyncStatusArray statuses;

	s_eThreadState = THREAD_STATE_NONE;
	if (l_InitInfo(&s_sendInfo) != TRUE)
		goto error;
	if (l_InitInfo(&s_recvInfo) != TRUE)
		goto error;
	if (l_InitInfo(&s_folderInfo) != TRUE)
		goto error;
	statuses.Add(s_sendInfo.mutex);
	statuses.Add(s_recvInfo.mutex);
	statuses.Add(s_folderInfo.mutex);
	if (statuses.GetNumber() != THREAD_MAX)
		goto error;
	s_pThreadWait = new CSyncWait(statuses);
	if (s_pThreadWait->Lock() != SYNC_OK)
		goto error;
	if (pthread_create(&s_sendInfo.handle, NULL, l_SendMain, &s_sendInfo) != 0)
		goto error;
	if (pthread_create(&s_recvInfo.handle, NULL, l_RecvMain, &s_recvInfo) != 0)
		goto error;
	if (pthread_create(&s_folderInfo.handle, NULL, l_FolderMain, &s_folderInfo) != 0)
		goto error;
	while (s_sendInfo.state == THREAD_STATE_NONE || s_recvInfo.state == THREAD_STATE_NONE
	    || s_folderInfo.state == THREAD_STATE_NONE)
		usleep(THREAD_INTERVAL);
	if (s_sendInfo.state != THREAD_STATE_RUN || s_recvInfo.state != THREAD_STATE_RUN
	    || s_folderInfo.state != THREAD_STATE_RUN)
		goto error;
	s_eThreadState = THREAD_STATE_RUN;
	s_pThreadWait->UnLock(UNLOCK_BROADCAST);
	return TRUE;

error:
	s_eThreadState = THREAD_STATE_ERROR;
	if (s_pThreadWait != NULL && s_pThreadWait->IsLock() == TRUE)
		s_pThreadWait->UnLock(UNLOCK_BROADCAST);
	return FALSE;
}

/* Stops the threads and waits for their end; returns TRUE. */
BOOL ThreadDestroy()
{
	if (s_eThreadState == THREAD_STATE_RUN) {
		s_eThreadState = THREAD_STATE_NONE;
		if (s_pThreadWait != NULL) {
			s_pThreadWait->Lock();
			s_pThreadWait->UnLock(UNLOCK_BROADCAST);
			delete s_pThreadWait;
			s_pThreadWait = NULL;
		}
	} else if (s_pThreadWait != NULL) {
		delete s_pThreadWait;
		s_pThreadWait = NULL;
	}
	if (s_sendInfo.handle != 0) {
		pthread_join(s_sendInfo.handle, NULL);
		s_sendInfo.handle = 0;
	}
	if (s_recvInfo.handle != 0) {
		pthread_join(s_recvInfo.handle, NULL);
		s_recvInfo.handle = 0;
	}
	if (s_folderInfo.handle != 0) {
		pthread_join(s_folderInfo.handle, NULL);
		s_folderInfo.handle = 0;
	}
	l_DeleteInfo(&s_sendInfo);
	l_DeleteInfo(&s_recvInfo);
	l_DeleteInfo(&s_folderInfo);
	return TRUE;
}

/* Returns the object of a thread (eTHREAD_TYPE), or NULL. */
CThreadBase *GetThreadClass(int type)
{
	static CThreadBase **threads[THREAD_MAX] = { &(CThreadBase *)s_pThreadSend, &(CThreadBase *)s_pThreadRecv,
		&(CThreadBase *)s_pThreadFolder };

	if (type >= 0) {
		if (type < THREAD_MAX)
			return *threads[type];
	}
	return NULL;
}

/* Returns the object of the calling thread, or NULL if it is not one of the three. */
CThreadBase *GetThreadSelfClass()
{
	pthread_t self = pthread_self();

	for (int i = 0; i < THREAD_MAX; i++) {
		CThreadBase *thread = GetThreadClass(i);

		if (thread != NULL && pthread_equal(self, thread->GetThreadHandleSelf()))
			return thread;
	}
	return NULL;
}

static BOOL l_InitInfo(THREAD_INFO *info)
{
	info->mutex = new CMutexObj;
	info->state = THREAD_STATE_NONE;
	return TRUE;
}

static BOOL l_DeleteInfo(THREAD_INFO *info)
{
	if (info->mutex != NULL) {
		delete info->mutex;
		info->mutex = NULL;
	}
	return TRUE;
}

/* The functions of the threads; arg is the THREAD_INFO. */
static void *l_SendMain(void *arg)
{
	THREAD_INFO *info = (THREAD_INFO *)arg;

	s_pThreadSend = new CThreadSend;
	info->state = THREAD_STATE_RUN;
	if (info->mutex->Lock() == SYNC_OK) {
		l_RunThread(s_pThreadSend);
		info->state = THREAD_STATE_NONE;
		info->mutex->UnLock();
	} else {
		info->state = THREAD_STATE_ERROR;
	}
	if (s_pThreadSend != NULL) {
		delete s_pThreadSend;
		s_pThreadSend = NULL;
	}
	return NULL;
}

static void *l_RecvMain(void *arg)
{
	THREAD_INFO *info = (THREAD_INFO *)arg;

	s_pThreadRecv = new CThreadRecv;
	info->state = THREAD_STATE_RUN;
	if (info->mutex->Lock() == SYNC_OK) {
		l_RunThread(s_pThreadRecv);
		info->state = THREAD_STATE_NONE;
		info->mutex->UnLock();
	} else {
		info->state = THREAD_STATE_ERROR;
	}
	if (s_pThreadRecv != NULL) {
		delete s_pThreadRecv;
		s_pThreadRecv = NULL;
	}
	return NULL;
}

static void *l_FolderMain(void *arg)
{
	THREAD_INFO *info = (THREAD_INFO *)arg;

	s_pThreadFolder = new CThreadFolder;
	info->state = THREAD_STATE_RUN;
	if (info->mutex->Lock() == SYNC_OK) {
		l_RunThread(s_pThreadFolder);
		info->state = THREAD_STATE_NONE;
		info->mutex->UnLock();
	} else {
		info->state = THREAD_STATE_ERROR;
	}
	if (s_pThreadFolder != NULL) {
		delete s_pThreadFolder;
		s_pThreadFolder = NULL;
	}
	return NULL;
}

/* Calls MainLoop until the threads have to end; returns 0. */
static int l_RunThread(CThreadBase *thread)
{
	while (s_eThreadState == THREAD_STATE_RUN) {
		if (thread->MainLoop() != TRUE)
			break;
		usleep(THREAD_INTERVAL);
	}
	return 0;
}
