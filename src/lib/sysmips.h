/*
 * The system call sysmips with the command MIPS_TASKFLAGS: sysmips(MIPS_TASKFLAGS, 0, &flags) reads the flags of the
 * process, sysmips(MIPS_TASKFLAGS, 1, flags) sets them. The kit's <sys/sysmips.h> declares four ints and does not
 * define the command, so the function is left unprototyped.
 */

#ifndef SYSMIPS_H
#define SYSMIPS_H

#define MIPS_TASKFLAGS 2061

#ifndef __cplusplus
extern int sysmips();
#endif

#endif /* SYSMIPS_H */
