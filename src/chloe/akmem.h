/*
 * /dev/akmem, the device of the PSBBN kernel that loads a program into physical memory and starts it in place of
 * Linux at the next reboot. The program is written at a file offset equal to its address.
 */

#ifndef AKMEM_H
#define AKMEM_H

#include <sys/ioctl.h>

/* The addresses that the device reserves for the program. */
typedef struct {
	unsigned int start;
	unsigned int end;
} AkmemSegment; /* size = 0x8 */

typedef struct {
	int count;
	AkmemSegment *segments;
} AkmemAlloc; /* size = 0x8 */

/* The entry of the program and its arguments. */
typedef struct {
	unsigned int entry;
	int argc;
	char **argv;
} AkmemCommit; /* size = 0xC */

#define AKMEM_IOC_ALLOC _IOW('W', 0, AkmemAlloc)
#define AKMEM_IOC_COMMIT _IOW('W', 1, AkmemCommit)

#endif
