/*
 * The IOP kernel calls that the encryption code (pfs_crypt.h, crypt.c) expects, on Linux.
 */

#include <stdlib.h>

#include "ps2cpnc.h"

/* The caller releases the memory with free. */
void *AllocSysMemory(int mode, int size, void *addr)
{
	return malloc(size);
}

/* A process has no interrupts to suspend. */
void CpuSuspendIntr(int *state)
{}

void CpuResumeIntr(int state)
{}
