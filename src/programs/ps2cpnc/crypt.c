/*
 * Encoding of a file of Linux with the key of the console: each 16-bit word, then the odd byte at the end, is inverted
 * and rotated right by the number of bits that the next byte of the key gives. The encrypted files of PFS
 * (pfs_crypt.h) have the opposite transformation. netconf encodes the settings that it copies to a memory card, and bn
 * the user and the password that it saves for a page.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#include "cfd/cfd.h"
#include "ps2cpnc.h"

/* The errors of read_encoded and write_decoded, with those of ps2cpnc.h. */
#define CRYPT_EOPEN (-3)
#define CRYPT_EREAD (-4)
#define CRYPT_EWRITE (-5)
#define CRYPT_ESEEK (-6)
#define CRYPT_EIO (-18)

/* A failed call returns the error number, negated, on the IOP; on Linux it returns -1, so never CRYPT_EIO. */
#define CRYPT_ERROR(result, error) ((result) == -EIO ? CRYPT_EIO : (error))

static unsigned char rotate_left8(unsigned char value, int count);
static unsigned char rotate_right8(unsigned char value, int count);
static unsigned short rotate_left16(unsigned short value, int count);
static unsigned short rotate_right16(unsigned short value, int count);

static int g_intrState;
static unsigned char g_consoleKey[32]; /* __cfd_symbol4 writes CONSOLE_KEY_SIZE bytes */

/* Returns the size of an open file and goes back to its start, a negative error otherwise. */
static int get_file_size(int fd)
{
	int size;
	int r;

	size = lseek(fd, 0, SEEK_END);
	if (size < 0)
		return CRYPT_ERROR(size, CRYPT_ESEEK);
	r = lseek(fd, 0, SEEK_SET);
	if (r < 0)
		return CRYPT_ERROR(r, CRYPT_ESEEK);
	return size;
}

/* Reads a file into a new buffer and encodes it; returns the size, or a negative error. */
static int read_encoded(const char *path, void **data)
{
	unsigned char *p;
	int fd;
	int size;
	int r;
	int i;
	int total;

	if (__cfd_symbol4(g_consoleKey) < 0)
		return CRYPT_ENOKEY;
	fd = open(path, O_RDONLY);
	if (fd < 0)
		return CRYPT_ERROR(fd, CRYPT_EOPEN);
	size = get_file_size(fd);
	if (size < 0)
		return size;
	CpuSuspendIntr(&g_intrState);
	*data = AllocSysMemory(0, size, NULL);
	CpuResumeIntr(g_intrState);
	if (*data == NULL) {
		close(fd);
		return CRYPT_ENOMEM;
	}
	p = *data;
	i = 0;
	total = 0;
	while (size != 0) {
		if (size / 2 != 0) {
			r = read(fd, p, 2);
			if (r < 0)
				return CRYPT_ERROR(r, CRYPT_EREAD);
			*(unsigned short *)p = ~*(unsigned short *)p;
			*(unsigned short *)p = rotate_right16(*(unsigned short *)p, g_consoleKey[i++]);
			size -= 2;
			total += 2;
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			p += 2;
		} else if (size != 0) { /* redundant as written */
			r = read(fd, p, 1);
			if (r < 0)
				return CRYPT_ERROR(r, CRYPT_EREAD);
			*p = ~*p;
			*p = rotate_right8(*p, g_consoleKey[i++]);
			size--;
			total++;
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
		}
	}
	close(fd);
	return total;
}

/* Decodes the data into a file; returns the size, or a negative error. */
static int write_decoded(const char *path, void *data, int size)
{
	unsigned char *p;
	unsigned short word;
	unsigned char byte;
	int fd;
	int r;
	int i;
	int total;
	int left;

	if (__cfd_symbol4(g_consoleKey) < 0)
		return CRYPT_ENOKEY;
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0777);
	if (fd < 0)
		return CRYPT_ERROR(fd, CRYPT_EOPEN);
	p = data;
	left = size;
	i = 0;
	total = 0;
	while (left != 0) {
		if (left / 2 != 0) {
			word = ~rotate_left16(*(unsigned short *)p, g_consoleKey[i++]);
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			r = write(fd, &word, 2);
			if (r < 0)
				return CRYPT_ERROR(r, CRYPT_EWRITE);
			p += 2;
			left -= 2;
			total += 2;
		} else if (left != 0) { /* redundant as written */
			byte = ~rotate_left8(*p, g_consoleKey[i++]);
			if (i == CONSOLE_KEY_SIZE)
				i = 0;
			r = write(fd, &byte, 1);
			if (r < 0)
				return CRYPT_ERROR(r, CRYPT_EWRITE);
			left--;
			total++;
		}
	}
	close(fd);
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

static int write_file(const char *path, const void *data, int size)
{
	int fd;

	fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0600);
	if (fd == -1)
		return -1;
	if (write(fd, data, size) != size) {
		close(fd);
		return -1;
	}
	close(fd);
	return 0;
}

int encode(const char *from, const char *to)
{
	void *data = NULL;
	int size;

	size = read_encoded(from, &data);
	if (size < 0)
		goto error;
	if (write_file(to, data, size) != 0)
		goto error;
	free(data);
	return 0;

error:
	if (data != NULL)
		free(data);
	return -1;
}

int decode(const char *from, const char *to)
{
	void *data = NULL;
	int size;

	if (read_linux(from, &data, &size) != 0)
		goto error;
	if (write_decoded(to, data, size) < 0)
		goto error;
	free(data);
	return 0;

error:
	if (data != NULL)
		free(data);
	return -1;
}
