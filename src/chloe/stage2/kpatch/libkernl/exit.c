/*
 * libkernl 2430: the calls that leave the program. The map of the memory is set
 * again first, since the program may have changed it.
 */

#include <eekernel.h>
#include "libkernl_internal.h"

void TerminateLibrary(void)
{
	InitTLB();
}

int ExecPS2(void *entry, void *gp, int argc, char **argv)
{
	TerminateLibrary();
	return _ExecPS2(entry, gp, argc, argv);
}

void LoadExecPS2(char *filename, int argc, char **argv)
{
	TerminateLibrary();
	_LoadExecPS2(filename, argc, argv);
}

void Exit(int status)
{
	TerminateLibrary();
	_Exit(status);
}

void ExecOSD(int argc, char **argv)
{
	TerminateLibrary();
	_ExecOSD(argc, argv);
}
