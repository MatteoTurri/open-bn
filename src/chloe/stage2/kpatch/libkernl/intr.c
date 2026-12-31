/*
 * libkernl 2430: the calls that enable and disable the interrupts of INTC and DMAC, and the
 * replacement of those on the alarms. The calls for threads turn the interrupts off meanwhile;
 * those that begin with i are for the interrupt handlers.
 */

#include <stddef.h>
#include <eekernel.h>
#include <eeregs.h>
#include "libkernl_internal.h"

int DisableIntc(int cause)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	ret = _DisableIntc(cause);
	__asm__ volatile("sync");
	if (eie) {
		EI();
	}
	return ret;
}

int EnableIntc(int cause)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	ret = _EnableIntc(cause);
	__asm__ volatile("sync");
	if (eie) {
		EI();
	}
	return ret;
}

int DisableDmac(int ch)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	ret = _DisableDmac(ch);
	__asm__ volatile("sync");
	if (eie) {
		EI();
	}
	return ret;
}

int EnableDmac(int ch)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	ret = _EnableDmac(ch);
	__asm__ volatile("sync");
	if (eie) {
		EI();
	}
	return ret;
}

int iEnableIntc(int cause)
{
	int ret;

	ret = _iEnableIntc(cause);
	__asm__ volatile("sync");
	return ret;
}

int iDisableIntc(int cause)
{
	int ret;

	ret = _iDisableIntc(cause);
	__asm__ volatile("sync");
	return ret;
}

int iEnableDmac(int ch)
{
	int ret;

	ret = _iEnableDmac(ch);
	__asm__ volatile("sync");
	return ret;
}

int iDisableDmac(int ch)
{
	int ret;

	ret = _iDisableDmac(ch);
	__asm__ volatile("sync");
	return ret;
}

static int kCopy(u_int *dst, u_int *src, u_int size);

/* The code at EENULL_ADDR: calls the handler of an alarm, whose address is in $3, and returns to the kernel. */
static u_int eenull[10] = {
	0x3c1d0008, /* the stack, from 64 bytes below this code */
	0x0060f809, /* the call */
	0x27bd1fc0,
	0x2403fff8, /* the system call ALARM_RETURN, negative */
	0x0000000c,
};

/* The entries InitAlarm() sets; the functions left out are those that SYS_LOOKUP returns. */
static struct syscall_ent SysEntry[] = {
	{ SYS_COPY, kCopy },
	{ SYS_LOOKUP, (void *)ALARM_PATCH_ADDR },
	{ ALARM_SET, NULL },
	{ ALARM_ISET, NULL },
	{ ALARM_RELEASE, NULL },
	{ ALARM_IRELEASE, NULL },
	{ ALARM_INTERRUPT, NULL },
	{ ALARM_RETURN, NULL },
};

/* Sets an entry of the table of the system calls. */
static void setup(int num, void *func)
{
	SYSCALL(SYS_SETUP);
}

/* Runs kCopy in kernel mode. */
static void Copy(void *dst, void *src, int size)
{
	SYSCALL(SYS_COPY);
}

/* Copies whole words into kernel memory. */
static int kCopy(u_int *dst, u_int *src, u_int size)
{
	u_int i;

	size >>= 2;
	for (i = 0; i < size; i++) {
		*dst++ = *src++;
	}
	return 0;
}

/* Returns the function of an entry in the code copied into the kernel. */
static void *GetEntryAddress(int num)
{
	SYSCALL(SYS_LOOKUP);
}

void InitAlarm(void)
{
	u_int i;

	/* An enabled compare interrupt of timer 3 is taken as the sign that the calls were replaced already. */
	if (*T3_MODE & T_MODE_CMPE_M) {
		return;
	}
	setup(SysEntry[0].num, SysEntry[0].func);
	Copy((void *)ALARM_PATCH_ADDR, alarm_srcfile, sizeof(alarm_srcfile));
	Copy((void *)EENULL_ADDR, eenull, sizeof(eenull));
	FlushCache(WRITEBACK_DCACHE);
	FlushCache(INVALIDATE_ICACHE);
	setup(SysEntry[1].num, SysEntry[1].func);
	for (i = 2; i < sizeof(SysEntry) / sizeof(SysEntry[0]); i++) {
		setup(SysEntry[i].num, GetEntryAddress(SysEntry[i].num));
	}
}
