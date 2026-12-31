/* libkernl 2430: on the first kernels, replaces ExecPS2. */

#include <stddef.h>
#include <eekernel.h>
#include "libkernl_internal.h"

static int kCopy(u_int *dst, u_int *src, u_int size);

/* The entries InitExecPS2() sets; the function left out is the one that SYS_LOOKUP returns. */
static struct syscall_ent SysEntry[] = {
	{ SYS_COPY, kCopy },
	{ SYS_LOOKUP, (void *)EXECPS2_PATCH_ADDR },
	{ EXECPS2_CALL, NULL },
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

/* Tells whether the kernel drops the version of the settings, as the first ones do. */
static int PatchIsNeeded(void)
{
	sceOsdConfigParam saved;
	sceOsdConfigParam test;

	GetOsdConfigParam(&saved);
	test = saved;
	test.version = 1;
	SetOsdConfigParam(&test);
	GetOsdConfigParam(&test);
	SetOsdConfigParam(&saved);
	return test.version == 0;
}

void InitExecPS2(void)
{
	u_int i;

	if (PatchIsNeeded()) {
		setup(SysEntry[0].num, SysEntry[0].func);
		Copy((void *)EXECPS2_PATCH_ADDR, execps2_srcfile, sizeof(execps2_srcfile));
		FlushCache(WRITEBACK_DCACHE);
		FlushCache(INVALIDATE_ICACHE);
		setup(SysEntry[1].num, SysEntry[1].func);
		for (i = 2; i < sizeof(SysEntry) / sizeof(SysEntry[0]); i++) {
			setup(SysEntry[i].num, GetEntryAddress(SysEntry[i].num));
		}
	}
}
