/*
 * What the engine asks of the system: its data tables (resources), the conversion between Shift JIS and UCS-2, threads,
 * events, locks and shared memory. Only the first three do something here.
 */

#include <pthread.h>
#include <string.h>
#include "atfindresource.h"
#include "atokengineattach.h"
#include "atokresource.h"
#include "kana.h"

/* The Shift JIS characters from 0x8740, the additional ones of NEC. */
#define NEC_LEAD_BYTE 0x87
#define NEC_TRAIL_FIRST 0x40
#define NEC_TRAIL_LAST 0x9C

/* The types of the resources. */
char szFKEYASSIGNINDEX[] = "FKEYASSIGNINDEX";
char szFKEYASSIGNDATA[] = "FKEYASSIGNDATA";
char szFKEYSTATETABLE[] = "FKEYSTATETABLE";
char szVFKEYASSIGNDATA[] = "VFKEYASSIGNDATA";
char szTUDURI[] = "TUDURI";
char szKEYTOPCMNDAT[] = "KEYTOPCMNDAT";
char szKEYTOP106DAT[] = "KEYTOP106DAT";
char szKEYTOP98DAT[] = "KEYTOP98DAT";
char szKEYTOP101DAT[] = "KEYTOP101DAT";
char szKEYTOPAXDAT[] = "KEYTOPAXDAT";
char szKEYTOPJ3100DAT[] = "KEYTOPJ3100DAT";

/* The characters of NEC in UCS-2, by the second byte; 0 = there is none. */
/* clang-format off */
unsigned short pW[96] = {
	0x2460, 0x2461, 0x2462, 0x2463, 0x2464, 0x2465, 0x2466, 0x2467,
	0x2468, 0x2469, 0x246A, 0x246B, 0x246C, 0x246D, 0x246E, 0x246F,
	0x2470, 0x2471, 0x2472, 0x2473, 0x2160, 0x2161, 0x2162, 0x2163,
	0x2164, 0x2165, 0x2166, 0x2167, 0x2168, 0x2169, 0x0000, 0x3349,
	0x3314, 0x3322, 0x334D, 0x3318, 0x3327, 0x3303, 0x3336, 0x3351,
	0x3357, 0x330D, 0x3326, 0x3323, 0x332B, 0x334A, 0x333B, 0x339C,
	0x339D, 0x339E, 0x338E, 0x338F, 0x33C4, 0x33A1, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x337B, 0x0000,
	0x301D, 0x301F, 0x2116, 0x33CD, 0x2121, 0x32A4, 0x32A5, 0x32A6,
	0x32A7, 0x32A8, 0x3231, 0x3232, 0x3239, 0x337E, 0x337D, 0x337C,
	0x2252, 0x2261, 0x222B, 0x222E, 0x2211, 0x221A, 0x22A5, 0x2220,
	0x221F, 0x22BF, 0x2235, 0x2229, 0x222A, 0x0000, 0x0000, 0x0000,
};
/* clang-format on */

void *AtFindResource(void *module, const char *name, const char *type)
{
	if (!strcmp(type, szFKEYASSIGNINDEX))
		return lpFKEYASSIGNINDEX;
	else if (!strcmp(type, szFKEYASSIGNDATA))
		return lpFKEYASSIGNDATA;
	else if (!strcmp(type, szFKEYSTATETABLE))
		return lpFKEYSTATETABLE;
	else if (!strcmp(type, szVFKEYASSIGNDATA))
		return lpVFKEYASSIGNDATA;
	else if (!strcmp(type, szTUDURI))
		return lpTUDURI;
	else if (!strcmp(type, szKEYTOPCMNDAT))
		return lpKEYTOPCMNDAT;
	else if (!strcmp(type, szKEYTOP106DAT))
		return lpKEYTOP106DAT;
	else if (!strcmp(type, szKEYTOP98DAT))
		return lpKEYTOP98DAT;
	else if (!strcmp(type, szKEYTOP101DAT))
		return lpKEYTOP101DAT;
	else if (!strcmp(type, szKEYTOPAXDAT))
		return lpKEYTOPAXDAT;
	else if (!strcmp(type, szKEYTOPJ3100DAT))
		return lpKEYTOPJ3100DAT;
	return 0;
}

char *AtLoadResource(void *module, void *resource)
{
	return (char *)resource;
}

char *AtLockResource(void *resource)
{
	return (char *)resource;
}

void AtUnlockResource(void *resource)
{}

void AtFreeResource(void *resource)
{}

int AtSizeofResource(void *module, void *resource)
{
	if (resource == lpFKEYASSIGNDATA)
		return 2200;
	if (resource == lpVFKEYASSIGNDATA)
		return 20;
	return 0; /* nothing asks for the size of the others */
}

int GetCurrentKanaLock()
{
	return 0;
}

unsigned short SolarisCodeBug(unsigned char *s)
{
	if (s[0] == NEC_LEAD_BYTE && s[1] >= NEC_TRAIL_FIRST && s[1] <= NEC_TRAIL_LAST)
		return pW[s[1] - NEC_TRAIL_FIRST];
	return 0;
}

int SJIStoUCS2(unsigned char *src, unsigned long len, unsigned short *dst, unsigned long size)
{
	int n = 0;
	int i;

	if (psjis2ucs) {
		n = psjis2ucs(src, len, dst, size, UCS_NAKATEN); /* for what has no conversion */
		/* The symbols that Windows converts to other characters than JIS. */
		for (i = 0; i < n; i++) {
			if (dst[i] == 0x00A2) /* the cent sign */
				dst[i] = 0xFFE0;
			else if (dst[i] == 0x00A3) /* the pound sign */
				dst[i] = 0xFFE1;
			else if (dst[i] == 0x2212) /* the minus sign */
				dst[i] = UCS_ZEN('-');
			else if (dst[i] == 0x00AC) /* the not sign */
				dst[i] = 0xFFE2;
			else if (dst[i] == 0x301C) /* the wave dash */
				dst[i] = UCS_ZEN('~');
			else if (dst[i] == 0x2016) /* the double vertical line */
				dst[i] = 0x2225;
		}
		dst[n] = 0;
	}
	return n;
}

int UCS2toSJIS(const unsigned short *src, unsigned long len, unsigned char *dst, unsigned long size)
{
	int n = 0;

	if (pucs2sjis)
		n = pucs2sjis(src, len, dst, size, '?');
	return n;
}

void *AtCreateThread(void *start, void *arg)
{
	pthread_t thread;
	int ret;

	ret = pthread_create(&thread, 0, (void *(*)(void *))start, arg);
	if (!ret)
		return (void *)thread;
	return 0;
}

void AtCloseThread(void *thread)
{
	if (thread)
		pthread_cancel((pthread_t)thread);
}

void AtTerminateThread(void *thread)
{
	if (thread)
		pthread_cancel((pthread_t)thread);
}

void AtSetThreadPriorityHIGH(void *thread)
{}

void AtSetThreadPriorityLOW(void *thread)
{}

void *AtCreateEvent()
{
	return 0;
}

void AtDestroyEvent(void *event)
{}

void AtSetEvent(void *event)
{}

void AtResetEvent(void *event)
{}

void *AtCreateMutex(const char *name)
{
	pthread_mutex_t *mutex;

	mutex = new pthread_mutex_t;
	/* The wrong way round: 0 is a success. It has no effect, because nothing waits for the lock. */
	if (mutex && !pthread_mutex_init(mutex, 0)) {
		delete mutex;
		mutex = 0;
	}
	return mutex;
}

void AtDestroyMutex(void *mutex)
{
	if (mutex)
		pthread_mutex_destroy((pthread_mutex_t *)mutex);
}

void AtReleaseMutex(void *mutex)
{
	if (mutex)
		pthread_mutex_unlock((pthread_mutex_t *)mutex);
}

unsigned long AtWaitForEvent(void *event, unsigned long timeout)
{
	return 0;
}

unsigned long AtWaitForMutex(void *mutex, unsigned long timeout)
{
	return 0;
}

unsigned long AtWaitForEventMutex(void *event, void *mutex, unsigned long timeout)
{
	return 0;
}

void *AtOpenMapMem(const char *name, unsigned long size)
{
	return 0;
}

void *AtGetMapPtr(void *map, unsigned long size)
{
	return 0;
}

void AtUnmapViewOfFile(void *mem)
{}

void AtDestroyMapMem(void *map)
{}
