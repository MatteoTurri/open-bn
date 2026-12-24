/*
 * Files and directories of a PFS partition, with the interface of stdio, dirent
 * and stat. The errors of the PFS library go to errno.
 */

#ifdef HAVE_CONFIG_H
#  include "config.h"
#endif

#include "defs.h"
#include "slib.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#include "lib/scepfsd.h"
#include "memcard/scemc.h"

#include "pfsfile.h"
#include "utils.h"

#define PFS_FILE_MODE	0600

#define NEEDS_PREFIX(path)	(!PFS_HAS_DEVICE(path) && get_dir_prefix())

/* A date of iox_stat_t */
typedef struct _PFSDateTime
{
	/* 0x00 */ unsigned char reserved;
	/* 0x01 */ unsigned char sec;
	/* 0x02 */ unsigned char min;
	/* 0x03 */ unsigned char hour;
	/* 0x04 */ unsigned char day;
	/* 0x05 */ unsigned char month;
	/* 0x06 */ short year;
} PFSDateTime; /* size = 0x8 */

static int pfs_read_buf_fill	(PFSFile	*fp);
static int pfs_read_buf_get	(PFSFile	*fp,
				 char		*buf,
				 int		 size);
static int pfs_write_buf_put	(PFSFile	*fp,
				 const char	*buf,
				 int		 size);
static void pfs_read_buf_shift	(PFSFile	*fp);
static void pfs_read_buf_reset	(PFSFile	*fp);

static int patmargin;

#define GET_OPEN_FLAGS(flags, mode) \
{ \
	if (strncmp(mode, "r+", 2) == 0) \
		flags = SCE_RDWR; \
	else if (strncmp(mode, "r", 1) == 0) \
		flags = SCE_RDONLY; \
	else if (strncmp(mode, "w+", 2) == 0) \
		flags = SCE_RDWR | SCE_CREAT | SCE_TRUNC; \
	else if (strncmp(mode, "w", 1) == 0) \
		flags = SCE_WRONLY | SCE_CREAT | SCE_TRUNC; \
	else if (strncmp(mode, "a+", 2) == 0) \
		flags = SCE_RDWR | SCE_CREAT | SCE_APPEND; \
	else if (strncmp(mode, "a", 1) == 0) \
		flags = SCE_WRONLY | SCE_CREAT | SCE_APPEND; \
	else \
		flags = 0; \
}

PFSFile *pfs_fopen(const char *path, const char *mode)
{
	PFSFile *fp;
	int flags;
	int fd;

	GET_OPEN_FLAGS(flags, mode);

	fd = scepfsOpen(path, flags, PFS_FILE_MODE);
	if (fd < 0) {
		errno = -fd;
		return NULL;
	}

	fp = s_malloc0(sizeof(PFSFile));
	if (!fp) {
		scepfsClose(fd);
		errno = ENOMEM;
	} else {
		fp->fd = fd;
		fp->path = s_strdup(path);
		fp->flags = flags;
		fp->read_ptr = fp->read_buf;
	}

	return fp;
}

PFSFile *pfs_fdopen(int fd, const char *mode)
{
	PFSFile *fp;
	int flags;

	GET_OPEN_FLAGS(flags, mode);

	fp = s_malloc0(sizeof(PFSFile));
	if (!fp) {
		errno = ENOMEM;
	} else {
		fp->fd = fd;
		fp->flags = flags;
		fp->read_ptr = fp->read_buf;
	}

	return fp;
}

PFSFile *pfs_fopen_tmpfile(const char *path, const char *mode)
{
	PFSFile *fp;

	fp = pfs_fopen(path, mode);
	if (fp)
		fp->is_tmpfile = 1;

	return fp;
}

int pfs_fclose(PFSFile *fp)
{
	int ret;

	if (!fp) {
		errno = EBADF;
		return -1;
	}

	/* NOTE: bug: after an error a temporary file is not removed */
	if (pfs_fflush(fp) < 0) {
		scepfsClose(fp->fd);
		s_free(fp->path);
		s_free(fp);
		return -1;
	}

	ret = scepfsClose(fp->fd);
	if (ret < 0) {
		errno = -ret;
		s_free(fp->path);
		s_free(fp);
		return -1;
	}

	if (fp->is_tmpfile && fp->path) {
		ret = scepfsRemove(fp->path);
		if (ret < 0) {
			errno = -ret;
			ret = -1;
		}
	}

	s_free(fp->path);
	s_free(fp);

	return ret;
}

int pfs_fgetc(PFSFile *fp)
{
	char c;

	if (!fp) {
		errno = EBADF;
		return -1;
	}

	if (fp->read_count == 0) {
		if (pfs_read_buf_fill(fp) <= 0)
			return -1;
	}
	pfs_read_buf_get(fp, &c, 1);

	return c;	/* NOTE: bug: the byte 0xFF comes out as EOF */
}

int pfs_fputc(int c, PFSFile *fp)
{
	unsigned char ch = c;

	if (!fp) {
		errno = EBADF;
		return -1;
	}

	if (pfs_fwrite(&ch, 1, 1, fp) == 0)
		return -1;

	return ch;
}

char *pfs_fgets(char *buf, int size, PFSFile *fp)
{
	int len = 0;
	char *p = buf;
	char *eol;
	int n;

	if (!fp) {
		errno = EBADF;
		return NULL;
	}

	while (len < size - 1) {
		eol = memchr(fp->read_ptr, '\n', fp->read_count);
		if (!eol) {
			int used = len + 1;	/* with the terminator */
			int got;

			got = pfs_read_buf_get(fp, p, size - used);
			p += got;
			len += got;

			n = pfs_read_buf_fill(fp);
			if (n < 0)
				return NULL;
			if (n == 0)
				break;
		} else {
			int used = len + 1;
			int line_len;
			int got;

			n = size - used;
			line_len = eol - fp->read_ptr + 1;
			got = pfs_read_buf_get(fp, p, MIN(n, line_len));
			p += got;
			len += got;
			break;
		}
	}
	*p = '\0';

	return len ? buf : NULL;
}

int pfs_fputs(const char *str, PFSFile *fp)
{
	if (*str != '\0')
		return pfs_fwrite(str, strlen(str), 1, fp) ? 0 : -1;

	return 0;
}

int pfs_fprintf(PFSFile *fp, const char *format, ...)
{
	char buf[8192];
	va_list args;

	va_start(args, format);
	vsnprintf(buf, sizeof(buf), format, args);
	va_end(args);

	if (pfs_fputs(buf, fp) == -1)
		return -1;

	return strlen(buf);
}

int pfs_ungetc(int c, PFSFile *fp)
{
	if (!fp) {
		errno = EBADF;
		return -1;
	}

	if (fp->read_count < PFS_BUFSIZE && fp->pos > 0) {
		memmove(fp->read_buf + 1, fp->read_ptr, fp->read_count);
		fp->read_ptr = fp->read_buf;
		fp->read_buf[0] = c;
		fp->read_count++;
		fp->pos--;
	} else
		return -1;

	return c;
}

size_t pfs_fread(void *ptr, size_t size, size_t nmemb, PFSFile *fp)
{
	size_t count = 0;
	size_t total;
	char *p = ptr;
	int n;

	if (!fp)
		return 0;

	total = size * nmemb;

	while (count < total) {
		n = pfs_read_buf_get(fp, p, total - count);
		p += n;
		count += n;

		if (count < total) {
			if (pfs_read_buf_fill(fp) <= 0)
				break;
		}
	}

	return count / size;
}

size_t pfs_fwrite(const void *ptr, size_t size, size_t nmemb, PFSFile *fp)
{
	int count = 0;
	int rest;
	const char *p = ptr;
	int n;

	if (!fp)
		return 0;

	rest = size * nmemb;

	/* Whole blocks do not go through the buffer */
	if (rest >= PFS_BUFSIZE) {
		if (pfs_fflush(fp) < 0)
			return 0;

		n = scepfsWrite(fp->fd, p, rest / PFS_BUFSIZE * PFS_BUFSIZE);
		if (n < 0) {
			errno = -n;
			return 0;
		}
		rest -= n;
		p += n;
		fp->pos += n;
		count += n;
	}

	while (rest > 0) {
		n = pfs_write_buf_put(fp, p, rest);
		rest -= n;
		p += n;
		count += n;
		fp->pos += n;

		if (fp->write_count == PFS_BUFSIZE) {
			if (pfs_fflush(fp) < 0)
				return 0;
		}
	}

	/* NOTE: bug: procmime.c passes a size of 0, which divides by zero */
	return count / size;
}

int pfs_fseek(PFSFile *fp, long offset, int whence)
{
	long pos;

	if (!fp) {
		errno = EBADF;
		return -1;
	}
	if (whence < SEEK_SET || whence > SEEK_END) {
		errno = EINVAL;
		return -1;
	}

	if (pfs_fflush(fp) < 0)
		return -1;

	pos = scepfsLseek(fp->fd, offset, whence);	/* NOTE: bug: SEEK_CUR does not count what is in the read buffer */
	if (pos < 0) {
		errno = -pos;
		return -1;
	}

	fp->pos = pos;
	pfs_read_buf_reset(fp);

	return 0;
}

long pfs_ftell(PFSFile *fp)
{
	if (!fp) {
		errno = EBADF;
		return -1;
	}

	return fp->pos;
}

void pfs_rewind(PFSFile *fp)
{
	pfs_fseek(fp, 0, SEEK_SET);
}

int pfs_ferror(PFSFile *fp)
{
	return 0;
}

int pfs_fflush(PFSFile *fp)
{
	int n;

	if (!fp) {
		errno = EBADF;
		return -1;
	}

	while (fp->write_count > 0) {
		n = scepfsWrite(fp->fd, fp->write_buf, fp->write_count);
		if (n < 0) {
			errno = -n;
			return -1;
		}
		fp->write_count -= n;
		if (fp->write_count > 0)
			memmove(fp->write_buf, fp->write_buf + n,
				fp->write_count);
	}

	return 0;
}

/* Sets the bytes that pfs_alloc() leaves free; returns 0 if margin is negative */
int pfs_set_patmargin(int margin)
{
	if (margin < 0)
		return 0;

	patmargin = margin;

	return 1;
}

/* Returns 0 if the partition has room for size bytes, or -1 with errno */
int pfs_alloc(int size)
{
	const char *prefix;
	int zones;
	int zone_size;
	long long free_size;

	if (size < 0) {
		errno = EINVAL;
		return -1;
	}

	prefix = get_dir_prefix();

	zones = scepfsDevctl(prefix, PDIOC_ZONEFREE, NULL, 0, NULL, 0);
	if (zones < 0) {
		errno = -zones;
		return -1;
	}
	zone_size = scepfsDevctl(prefix, PDIOC_ZONESZ, NULL, 0, NULL, 0);
	if (zone_size < 0) {
		errno = -zone_size;
		return -1;
	}

	free_size = (long long)zones * zone_size - patmargin;
	if (free_size < 0)
		free_size = 0;

	if (free_size < size) {
		errno = ENOSPC;
		return -1;
	}

	return 0;
}

/* Fills the read buffer. Returns the bytes read, 0 at the end or if full, -1 on error. */
static int pfs_read_buf_fill(PFSFile *fp)
{
	int n;

	if (!fp) {
		errno = EBADF;
		return -1;
	}

	if (fp->read_count == PFS_BUFSIZE)
		return 0;

	pfs_read_buf_shift(fp);

	n = scepfsRead(fp->fd, fp->read_ptr + fp->read_count,
		       PFS_BUFSIZE - fp->read_count);
	if (n < 0) {
		errno = -n;
		return -1;
	}
	fp->read_count += n;

	return n;
}

static int pfs_read_buf_get(PFSFile *fp, char *buf, int size)
{
	int n;

	n = MIN(size, fp->read_count);
	memcpy(buf, fp->read_ptr, n);
	fp->read_ptr += n;
	fp->read_count -= n;
	fp->pos += n;
	if (fp->read_count == 0)
		pfs_read_buf_reset(fp);

	return n;
}

static int pfs_write_buf_put(PFSFile *fp, const char *buf, int size)
{
	int n;

	if (fp->write_count == PFS_BUFSIZE)
		return 0;

	n = PFS_BUFSIZE - fp->write_count;
	if (size < n)
		n = size;
	memcpy(fp->write_buf + fp->write_count, buf, n);
	fp->write_count += n;

	return n;
}

static void pfs_read_buf_shift(PFSFile *fp)
{
	if (fp->read_ptr > fp->read_buf) {
		memmove(fp->read_buf, fp->read_ptr, fp->read_count);
		fp->read_ptr = fp->read_buf;
	}
}

static void pfs_read_buf_reset(PFSFile *fp)
{
	fp->read_ptr = fp->read_buf;
	fp->read_count = 0;
}

int pfs_chdir(const char *path)
{
	char *fullpath;
	int ret;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		ret = scepfsChdir(fullpath);
		s_free(fullpath);
	} else
		ret = scepfsChdir(path);

	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}

int pfs_mkdir(const char *path, int mode)
{
	char *fullpath;
	int ret;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		ret = scepfsMkdir(fullpath, mode);
		s_free(fullpath);
	} else
		ret = scepfsMkdir(path, mode);

	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}

int pfs_rmdir(const char *path)
{
	char *fullpath;
	int ret;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		ret = scepfsRmdir(fullpath);
		s_free(fullpath);
	} else
		ret = scepfsRmdir(path);

	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}

int pfs_rename(const char *oldpath, const char *newpath)
{
	int ret;

	ret = scepfsRename(oldpath, newpath);
	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}

static time_t pfs_stat_time_convert(const PFSDateTime *date)
{
	struct tm tm;
	time_t t;

	memset(&tm, 0, sizeof(tm));
	tm.tm_sec = date->sec;
	tm.tm_min = date->min;
	tm.tm_hour = date->hour;
	tm.tm_mday = date->day;
	tm.tm_mon = date->month;	/* tm_mon starts from 0: a month late, as every time compared with it */
	tm.tm_year = date->year - 1900;

	t = mktime(&tm);
	if (t < 0) {
		printf("pfs_stat_time_convert(): mktime() failed\n");
		return 0;
	}

	return t + tzoffset_sec(&t);
}

int pfs_stat(const char *path, PFSStat *buf)
{
	iox_stat_t st;
	char *fullpath;
	int ret;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		/* not fullpath: it fails; only the remove_*() functions of utils.c pass a path without a device */
		ret = scepfsGetstat(path, &st);
		s_free(fullpath);
	} else
		ret = scepfsGetstat(path, &st);

	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	buf->mode = st.mode;
	buf->size = st.size;
	buf->atime = pfs_stat_time_convert((PFSDateTime *)st.atime);
	buf->mtime = pfs_stat_time_convert((PFSDateTime *)st.mtime);
	buf->ctime = pfs_stat_time_convert((PFSDateTime *)st.ctime);

	return 0;
}

int pfs_unlink(const char *path)
{
	return pfs_remove(path);
}

int pfs_remove(const char *path)
{
	char *fullpath;
	int ret;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		ret = scepfsRemove(fullpath);
		s_free(fullpath);
	} else
		ret = scepfsRemove(path);

	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}

PFSDir *pfs_opendir(const char *path)
{
	PFSDir *dir;
	char *fullpath;
	int fd;

	if (NEEDS_PREFIX(path)) {
		fullpath = s_strconcat(get_dir_prefix(), path, NULL);
		fd = scepfsDopen(fullpath);
		s_free(fullpath);
	} else
		fd = scepfsDopen(path);

	if (fd < 0) {
		errno = -fd;
		return NULL;
	}

	dir = s_malloc(sizeof(PFSDir));
	dir->fd = fd;

	return dir;
}

char *pfs_readdir(PFSDir *dir)
{
	iox_dirent_t ent;
	int ret;

	ret = scepfsDread(dir->fd, &ent);
	if (ret < 0) {
		errno = -ret;
		return NULL;
	}
	if (ret == 0)
		return NULL;

	strcpy(dir->name, ent.name);

	return dir->name;
}

int pfs_closedir(PFSDir *dir)
{
	int ret;

	ret = scepfsDclose(dir->fd);
	s_free(dir);
	if (ret < 0) {
		errno = -ret;
		return -1;
	}

	return 0;
}
