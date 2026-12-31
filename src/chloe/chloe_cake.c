/*
 * Chloe library: ChloeCake (loads a program into /dev/akmem) and two hash setters.
 */

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "akmem.h"
#include "chloe.h"

/* The program is loaded 1 MB from the start of the memory. */
#define LOAD_ADDR 0x100000

/* Loads the program in buf into /dev/akmem at LOAD_ADDR: unscrambles it in place (buf[i] ^= ~buf[i-1]), reserves its
   pages, writes it and commits it with its arguments. Returns 0, or the positive errno of the first failure. */
int ChloeCake(void *buf, int size, int argCount, int args)
{
	int *p = (int *)buf;
	int fd;
	int i, n;
	AkmemAlloc alloc;
	AkmemSegment window;
	AkmemSegment *seg;
	AkmemCommit commit;

	for (i = 1, n = size / 4; i < n; i++)
		p[i] ^= ~p[i - 1];

	fd = open("/dev/akmem", O_WRONLY);
	if (fd < 0)
		goto err;

	seg = &window;
	alloc.count = 1;
	alloc.segments = seg;
	seg->start = (LOAD_ADDR / getpagesize()) * getpagesize();
	seg->end = ((size + LOAD_ADDR + getpagesize() - 1) / getpagesize()) * getpagesize();
	if (ioctl(fd, AKMEM_IOC_ALLOC, &alloc) < 0)
		goto err;
	if (lseek(fd, LOAD_ADDR, SEEK_SET) < 0)
		goto err;
	if (write(fd, buf, size) < 0)
		goto err;
	commit.entry = LOAD_ADDR;
	commit.argc = argCount;
	commit.argv = (char **)args;
	if (ioctl(fd, AKMEM_IOC_COMMIT, &commit) < 0)
		goto err;
	if (close(fd) < 0)
		goto err;
	return 0;
err:
	return errno;
}

int ChloeSlices(ChloeObj *p, unsigned int addr)
{
	p->hash += 1;
	return 0;
}

int ChloePlum(ChloeObj *p, int value)
{
	p->hash += 0x12342;
	return 0;
}
