/* libkernl 2430: _InitSys, called by crt0 before main. */

#include <eekernel.h>
#include "libkernl_internal.h"

static u_int *_FindAddress(u_int value);
static void setup(int num, void *func);

static struct syscall_ent SysEntry[] = {
	{ SYS_FIND, _FindAddress },
};

static int unused = 0; /* unused, but part of the layout */
int __sce_sema_id = 0;
int __sce_eh_sema_id = 0;
static u_int *syscall_table = 0;

/* Creates the locks for malloc and exception handling. */
void supplement_crt0(void)
{
	struct SemaParam sp1;
	struct SemaParam sp2;

	sp1.maxCount = 1;
	sp1.initCount = 1;
	sp2.maxCount = 1;
	sp2.initCount = 1;
	__sce_sema_id = CreateSema(&sp1);
	__sce_eh_sema_id = CreateSema(&sp2);
}

/* Returns the first place in the memory of the kernel that holds the value. */
static u_int *_FindAddress(u_int value)
{
	u_int *p;

	for (p = (u_int *)0x80000000; *p != value; p++)
		;
	return p;
}

/* Runs _FindAddress in kernel mode. */
static u_int *FindAddress(u_int value)
{
	SYSCALL(SYS_FIND);
}

/* Returns the table of the system calls, found through an entry just set. */
u_int *InitSystemCallTableAddress(void)
{
	setup(SysEntry[0].num, SysEntry[0].func);
	return FindAddress((u_int)_FindAddress) - SYS_FIND;
}

/* Sets an entry of the table of the system calls. */
static void setup(int num, void *func)
{
	SYSCALL(SYS_SETUP);
}

/* Sets an entry and returns its place. */
u_int *SetSystemCallTableEntry(int num, void *func)
{
	SYSCALL(SYS_SETUP);
	return &syscall_table[num]; /* NOTE: bug: syscall_table is never set */
}

void _InitSys(void)
{
	supplement_crt0();
	InitSystemCallTableAddress();
	InitAlarm();
	InitThread();
	InitExecPS2();
	InitTLBFunctions();
}
