/*
 * CManager: the thread that analyzes the reading while the user goes on typing. It needs events and locks, but those of
 * Linux are stand-ins that never wait: the thread would analyze without a pause, at the same time as the session. So a
 * client has to turn it off (0 in ATOKOPENPARM::sepaThreadOn): without a value it is on. The comments below are for
 * events and locks that wait.
 */

#include "consthin.h"
#include "atfindresource.h"
#include "cmanager.h"
#include "mgrdata.h"

#define SEPATHREAD_TIMEOUT 10000 /* ms */

int fEnableThread = 1;
void *hDummyThread = 0; /* CheckCreateThread(): only to see whether a thread can be made */

int DummyThread(void *arg)
{
	return 0;
}

int SepaThreadMain(void *arg)
{
	return ((CManager *)arg)->SepaThreadMainInClass();
}

/* Does one step of the analysis each time that sepaStartEvent is set, until sepaStopReq. */
int CManager::SepaThreadMainInClass()
{
	void *handles[2] = { sepaStartEvent, sepaMutex };
	unsigned long result;

	sepaStopReq = 0;
	for (;;) {
		result = AtWaitForEventMutex(handles[0], handles[1], ATWAIT_FOREVER);
		if (result != ATWAIT_OK && result != ATWAIT_OK_MUTEX)
			break;
		if (sepaStopReq) {
			AtReleaseMutex(sepaMutex);
			break;
		}
		AtSetEvent(sepaBegunEvent);
		SepamainBackGroundCall();
		AtReleaseMutex(sepaMutex);
	}
	return 0;
}

void CManager::CreateSyncObjects()
{
	sepaStartEvent = AtCreateEvent();
	sepaBegunEvent = AtCreateEvent();
	sepaMutex = AtCreateMutex(0);
}

void CManager::DeleteSyncObjects()
{
	if (sepaStartEvent) {
		AtDestroyEvent(sepaStartEvent);
		sepaStartEvent = 0;
	}
	if (sepaBegunEvent) {
		AtDestroyEvent(sepaBegunEvent);
		sepaBegunEvent = 0;
	}
	if (sepaMutex) {
		AtDestroyMutex(sepaMutex);
		sepaMutex = 0;
	}
}

/* Has the thread analyze; the first time it makes it. */
void CManager::WakeupSepaThread()
{
	AtSetEvent(sepaStartEvent);
	if (!sepaThread) {
		sepaThread = AtCreateThread((void *)SepaThreadMain, this);
		AtSetThreadPriorityLOW(sepaThread);
	}
}

/* Returns when the thread has done what WakeupSepaThread() asked. A thread that takes too long is killed. */
void CManager::WaitSepaThread()
{
	if (!sepaThread)
		return;
	if (AtWaitForMutex(sepaMutex, SEPATHREAD_TIMEOUT) == ATWAIT_TIMEOUT) {
		AtTerminateThread(sepaThread);
		sepaThread = 0;
		return;
	}
	if (AtWaitForEvent(sepaStartEvent, 0) == ATWAIT_OK) {
		/* It has not begun yet: the event is given back, and it is waited for. */
		AtResetEvent(sepaBegunEvent);
		AtReleaseMutex(sepaMutex);
		AtSetEvent(sepaStartEvent);
		if (AtWaitForEvent(sepaBegunEvent, SEPATHREAD_TIMEOUT) == ATWAIT_TIMEOUT) {
			AtTerminateThread(sepaThread);
			sepaThread = 0;
			return;
		}
		if (AtWaitForMutex(sepaMutex, SEPATHREAD_TIMEOUT) == ATWAIT_TIMEOUT) {
			AtTerminateThread(sepaThread);
			sepaThread = 0;
			return;
		}
	}
	AtReleaseMutex(sepaMutex);
}

/* Nothing calls it. */
void CManager::StopSepaThread()
{
	if (!sepaThread)
		return;
	AtResetEvent(sepaStartEvent);
	if (AtWaitForMutex(sepaMutex, SEPATHREAD_TIMEOUT) == ATWAIT_TIMEOUT) {
		AtTerminateThread(sepaThread);
		sepaThread = 0;
		return;
	}
	sepaStopReq = 1;
	AtSetThreadPriorityHIGH(sepaThread);
	AtReleaseMutex(sepaMutex);
	AtSetEvent(sepaStartEvent);
	AtCloseThread(sepaThread);
	sepaThread = 0;
}

/* Makes a thread that does nothing, once; if it cannot, fEnableThread becomes 0. */
void CManager::CheckCreateThread()
{
	if (hDummyThread || !fEnableThread)
		return;
	hDummyThread = AtCreateThread((void *)DummyThread, 0);
	if (!hDummyThread)
		fEnableThread = 0;
}

void CManager::CheckDeleteThread()
{
	if (hDummyThread) {
		AtCloseThread(hDummyThread);
		hDummyThread = 0;
	}
	if (sepaThread) {
		AtCloseThread(sepaThread);
		sepaThread = 0;
	}
}
