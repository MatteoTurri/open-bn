/*
 * Reading and writing of the encrypted files (.dat) of PFS, static in each file that includes this one. The key is
 * bound to the console: the data is inverted and each 16-bit word, then the odd byte at the end, is rotated by the
 * number of bits that the next byte of the key gives, to the right when reading; writing does the reverse.
 */

#ifndef PFS_CRYPT_H
#define PFS_CRYPT_H

#include <unistd.h>

#include "cfd/cfd.h"
#include "lib/scepfsd.h"
#include "memcard/scemc.h"
#include "ps2cpnc.h"

static unsigned char rotate_left8(unsigned char value, int count);
static unsigned char rotate_right8(unsigned char value, int count);
static unsigned short rotate_left16(unsigned short value, int count);
static unsigned short rotate_right16(unsigned short value, int count);

static int g_intrState;
static unsigned char g_consoleKey[32]; /* __cfd_symbol4 writes CONSOLE_KEY_SIZE bytes */

/* Returns the size of an open file and goes back to its start, -1 on error. */
static int get_file_size(int fd)
{
	int size;
	int r;

	size = scepfsLseek(fd, 0, SCE_SEEK_END);
	if (size < 0) {
		set_errcode(ERR_PFS, ERR_PFS_LSEEK, size);
		return -1;
	}
	r = scepfsLseek(fd, 0, SCE_SEEK_SET);
	if (r < 0) {
		set_errcode(ERR_PFS, ERR_PFS_LSEEK, r);
		return -1;
	}
	return size;
}

/* Decrypts a file into a new buffer; returns the size, negative on error. */
static int read_encrypted(const char *path, void **data)
{
	unsigned char *p;
	int fd;
	int size;
	int r;
	int i;
	int total;

	if (__cfd_symbol4(g_consoleKey) < 0)
		return CRYPT_ENOKEY;
	fd = scepfsOpen(path, SCE_RDONLY);
	if (fd < 0) {
		set_errcode(ERR_PFS, ERR_PFS_OPEN, fd);
		return -1;
	}
	size = get_file_size(fd);
	if (size < 0)
		return size;
	CpuSuspendIntr(&g_intrState);
	*data = AllocSysMemory(0, size, NULL);
	CpuResumeIntr(g_intrState);
	if (*data == NULL) {
		close(fd); /* NOTE: bug: fd is a descriptor of pfsd, not of Linux */
		return CRYPT_ENOMEM;
	}
	p = *data;
	i = 0;
	total = 0;
	while (size != 0) {
		if (size / 2 != 0) {
			r = scepfsRead(fd, p, 2);
			if (r < 0) {
				set_errcode(ERR_PFS, ERR_PFS_READ, r);
				return -1;
			}
			*(unsigned short *)p = ~*(unsigned short *)p;
			*(unsigned short *)p = rotate_right16(*(unsigned short *)p, g_consoleKey[i++]);
			size -= 2;
			total += 2;
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			p += 2;
		} else if (size != 0) { /* redundant as written */
			r = scepfsRead(fd, p, 1);
			if (r < 0) {
				set_errcode(ERR_PFS, ERR_PFS_READ, r);
				return -1;
			}
			*p = ~*p;
			*p = rotate_right8(*p, g_consoleKey[i++]);
			size--;
			total++;
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
		}
	}
	scepfsClose(fd);
	return total;
}

/* Encrypts data into a file; returns the size, negative on error. */
static int write_encrypted(const char *path, void *data, int size)
{
	unsigned char *p;
	unsigned short word;
	unsigned char byte;
	int fd;
	int left;
	int r;
	int i;
	int total;

	if (__cfd_symbol4(g_consoleKey) < 0)
		return CRYPT_ENOKEY;
	fd = scepfsOpen(path, SCE_WRONLY | SCE_CREAT | SCE_TRUNC, 0777);
	if (fd < 0) {
		set_errcode(ERR_PFS, ERR_PFS_OPEN, fd);
		return -1;
	}
	p = data;
	left = size;
	i = 0;
	total = 0;
	while (left != 0) {
		if (left / 2 != 0) {
			word = ~rotate_left16(*(unsigned short *)p, g_consoleKey[i++]);
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			r = scepfsWrite(fd, &word, 2);
			if (r < 0) {
				set_errcode(ERR_PFS, ERR_PFS_WRITE, r);
				return -1;
			}
			p += 2;
			left -= 2;
			total += 2;
		} else if (left != 0) { /* redundant as written */
			byte = ~rotate_left8(*p, g_consoleKey[i++]);
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			r = scepfsWrite(fd, &byte, 1);
			if (r < 0) {
				set_errcode(ERR_PFS, ERR_PFS_WRITE, r);
				return -1;
			}
			left--;
			total++;
		}
	}
	scepfsClose(fd);
	return total;
}

static unsigned char rotate_left8(unsigned char value, int count)
{
	while (count != 0) {
		value = (value >> 7) | (value << 1);
		count--;
	}
	return value;
}

static unsigned char rotate_right8(unsigned char value, int count)
{
	while (count != 0) {
		value = (value >> 1) | (value << 7);
		count--;
	}
	return value;
}

static unsigned short rotate_left16(unsigned short value, int count)
{
	while (count != 0) {
		value = (value >> 15) | (value << 1);
		count--;
	}
	return value;
}

static unsigned short rotate_right16(unsigned short value, int count)
{
	while (count != 0) {
		value = (value >> 1) | (value << 15);
		count--;
	}
	return value;
}

#endif
