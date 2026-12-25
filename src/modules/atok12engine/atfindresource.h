/*
 * The At functions: resources, code conversion, threads and shared memory of the engine on Linux.
 */

#ifndef ATOK12ENGINE_ATFINDRESOURCE_H
#define ATOK12ENGINE_ATFINDRESOURCE_H

/* The resources are in the engine itself; the handle of one is its address. */
void *AtFindResource(void *module, const char *name, const char *type);
char *AtLoadResource(void *module, void *resource);
char *AtLockResource(void *resource);
void AtUnlockResource(void *resource);
void AtFreeResource(void *resource);
int AtSizeofResource(void *module, void *resource);

int GetCurrentKanaLock();

/* The UCS-2 code of the Shift JIS character at s that the converter gets wrong, 0 if there is none. */
unsigned short SolarisCodeBug(unsigned char *s);

/* The length of the result. */
int SJIStoUCS2(unsigned char *src, unsigned long len, unsigned short *dst, unsigned long size);
int UCS2toSJIS(const unsigned short *src, unsigned long len, unsigned char *dst, unsigned long size);

void *AtCreateThread(void *start, void *arg);
void AtCloseThread(void *thread);
void AtTerminateThread(void *thread);
void AtSetThreadPriorityHIGH(void *thread);
void AtSetThreadPriorityLOW(void *thread);

/* There are no events and no shared memory on Linux, and the waits return at once. */
void *AtCreateEvent();
void AtDestroyEvent(void *event);
void AtSetEvent(void *event);
void AtResetEvent(void *event);
void *AtCreateMutex(const char *name);
void AtDestroyMutex(void *mutex);
void AtReleaseMutex(void *mutex);
unsigned long AtWaitForEvent(void *event, unsigned long timeout);
unsigned long AtWaitForMutex(void *mutex, unsigned long timeout);
unsigned long AtWaitForEventMutex(void *event, void *mutex, unsigned long timeout);
/* What the waits return, and the timeout that never ends. */
#define ATWAIT_OK 0
#define ATWAIT_OK_MUTEX 1 /* AtWaitForEventMutex(): the second one */
#define ATWAIT_TIMEOUT 258
#define ATWAIT_FOREVER 0xFFFFFFFF
void *AtOpenMapMem(const char *name, unsigned long size);
void *AtGetMapPtr(void *map, unsigned long size);
void AtUnmapViewOfFile(void *mem);
void AtDestroyMapMem(void *map);

#endif
