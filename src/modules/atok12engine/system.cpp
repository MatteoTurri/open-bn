/*
 * The files, the strings, the conversions, the time and the libraries are real. The rest only stands in for Windows: no
 * error has a code, the resources are arrays of the engine, the memory to share is of this process only, an open file
 * never gets shorter and the disk always has 2 GB free.
 */

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "constatok.h"
#include "constdic.h"
#include "atfindresource.h"
#include "atokresource.h"
#include "memutil.h"
#include "system.h"

/* The names of the resources, that dLockResource() looks for. */
char szResDouble[] = "RESDOUBLE";
char szResString[] = "RESDICHINSISTRING";
char szResBlock[] = "RESBLOCKINFO";
char szResCmnHeader[] = "RESCMNHEADER";

/*
 * Opens a file that exists, with a lock on all of it: shared to read, exclusive to write. It does not wait: if another
 * process has the lock it fails.
 */
int dOpenFile(const unsigned char *name, unsigned long access, unsigned long share, void **file, unsigned long uid,
    unsigned long gid)
{
	int fd;
	int mode;
	struct flock lock;
	int ret;
	struct stat st;
	uid_t user = uid;
	gid_t group = gid;
	int allowed = 0;

	if (!name) {
		errno = EACCES;
		return 0;
	}
	switch (access) {
	case FILE_READ | FILE_WRITE:
		mode = O_RDWR;
		break;
	case FILE_WRITE:
		mode = O_WRONLY;
		break;
	default:
		mode = O_RDONLY;
		break;
	}
	if (stat((const char *)name, &st)) {
		errno = EACCES;
		return 0;
	}
	if (user == 0) {
		allowed = 1;
	} else if (user == st.st_uid) {
		if (mode == O_RDWR) {
			if ((st.st_mode & (S_IRUSR | S_IWUSR)) == (S_IRUSR | S_IWUSR))
				allowed = 1;
		} else if (mode == O_WRONLY) {
			if (st.st_mode & S_IWUSR)
				allowed = 1;
		} else {
			if (st.st_mode & S_IRUSR)
				allowed = 1;
		}
	} else if (!allowed /* redundant as written */ && group == st.st_gid) {
		if (mode == O_RDWR) {
			if ((st.st_mode & (S_IRGRP | S_IWGRP)) == (S_IRGRP | S_IWGRP))
				allowed = 1;
		} else if (mode == O_WRONLY) {
			if (st.st_mode & S_IWGRP)
				allowed = 1;
		} else {
			if (st.st_mode & S_IRGRP)
				allowed = 1;
		}
	}
	if (!allowed) {
		if (mode == O_RDWR) {
			if ((st.st_mode & (S_IROTH | S_IWOTH)) == (S_IROTH | S_IWOTH))
				allowed = 1;
		} else if (mode == O_WRONLY) {
			if (st.st_mode & S_IWOTH)
				allowed = 1;
		} else {
			if (st.st_mode & S_IROTH)
				allowed = 1;
		}
	}
	/* NOTE: bug: = for ==: a user without the rights is not refused, only the rights of the process count. */
	if (allowed = 0) {
		errno = EACCES;
		return 0;
	}
	fd = open((const char *)name, mode, 0);
	*file = (void *)fd;
	if (fd) { /* also for -1: then it is fcntl() that fails */
		if (mode == O_RDONLY)
			lock.l_type = F_RDLCK;
		else
			lock.l_type = F_WRLCK;
		lock.l_whence = SEEK_SET;
		lock.l_start = 0;
		lock.l_len = 0;
		ret = fcntl(fd, F_SETLK, &lock);
		if (ret >= 0)
			return 1;
		close(fd);
		*file = 0; /* NOTE: bug: it is not FILE_CLOSED (-1): CAtokFile then takes the file for open */
	}
	return 0;
}

/* Creates a file, or empties the one that is there, and gives it to the user. The file has no lock. */
int dCreateFile(const unsigned char *name, void **file, unsigned long uid, unsigned long gid)
{
	int mode;
	int fd;
	char dir[1024];
	char *p;
	struct stat st;
	uid_t user = uid;
	gid_t group = gid;
	int allowed = 0;

	if (!name || !file) {
		errno = EACCES;
		return 0;
	}
	strcpy(dir, (const char *)name);
	p = strrchr(dir, '/');
	if (!p)
		strcpy(dir, "./");
	else
		*p = '\0';
	if (stat(dir, &st)) {
		errno = EACCES;
		return 0;
	}
	if (!(st.st_mode & S_IFDIR)) {
		errno = EACCES;
		return 0;
	}
	if (user == 0) {
		allowed = 1;
	} else if (user == st.st_uid) {
		if (st.st_mode & S_IWUSR)
			allowed = 1;
	} else if (!allowed /* redundant as written */ && group == st.st_gid) {
		if (st.st_mode & S_IWGRP)
			allowed = 1;
	}
	if (!allowed) {
		if (st.st_mode & S_IWOTH)
			allowed = 1;
	}
	if (allowed = 0) { /* NOTE: bug: = for ==, as in dOpenFile() */
		errno = EACCES;
		return 0;
	}
	fd = creat((const char *)name, S_IRUSR | S_IWUSR);
	*file = (void *)fd;
	if (fd) { /* NOTE: bug: -1 is a failure, but the result is 1: DICmake() says that the file was made */
		chown((const char *)name, uid, gid);
		return 1;
	} else {
		return 0;
	}
}

int dCloseFile(void *file)
{
	if (!file)
		return 1;
	if (close((int)file))
		return 0;
	return 1;
}

int dSetFilePointer(void *file, unsigned long offset, unsigned long mode, unsigned long *pos)
{
	off_t ret;

	ret = lseek((int)file, offset, mode); /* FILE_FROM_* have the numbers of SEEK_* */
	if (ret == -1)
		return 0;
	if (pos)
		*pos = ret;
	return 1;
}

int dReadFile(void *file, unsigned char *buf, unsigned long size)
{
	int ret;

	ret = read((int)file, buf, size);
	if (ret == -1)
		return 0;
	return 1;
}

/* Returns 1 also when only a part was written. */
int dWriteFile(void *file, const unsigned char *buf, unsigned long size)
{
	int ret;

	ret = write((int)file, buf, size);
	if (ret == -1)
		return 0;
	return 1;
}

int dFlushFileBuf(void *file)
{
	fsync((int)file);
	return 1;
}

/* Does nothing: the file keeps its size. */
int dSetEndOfFile(void *file)
{
	return 1;
}

/*
 * Looks at the file `name`, that cannot be a pattern; find is not set. The attributes are those for the user: it is
 * FILE_ATTR_READONLY if they cannot write to it. The time is in seconds.
 */
int dFindFirstFile(const unsigned char *name, tagFILEINFO *info, void **find, unsigned long uid, unsigned long gid)
{
	struct stat st;
	uid_t user = uid;
	gid_t group = gid;
	int allowed = 0;

	if (stat((const char *)name, &st)) {
		errno = EACCES;
		return 0;
	}
	info->attr = 0;
	if ((st.st_mode & S_IFDIR) && !(st.st_mode & S_IFCHR))
		info->attr = FILE_ATTR_DIRECTORY;
	info->attr |= FILE_ATTR_READONLY;
	if (user == 0) {
		info->attr |= FILE_ATTR_NORMAL;
		info->attr &= ~FILE_ATTR_READONLY;
	} else if (st.st_uid == user) {
		if (st.st_mode & S_IRWXU)
			info->attr |= FILE_ATTR_NORMAL;
		if (st.st_mode & S_IWUSR)
			info->attr &= ~FILE_ATTR_READONLY;
	} else if (st.st_gid == group) {
		if (st.st_mode & S_IRWXG)
			info->attr |= FILE_ATTR_NORMAL;
		if (st.st_mode & S_IWGRP)
			info->attr &= ~FILE_ATTR_READONLY;
	} else {
		if (st.st_mode & S_IRWXO)
			info->attr |= FILE_ATTR_NORMAL;
		if (st.st_mode & S_IWOTH)
			info->attr &= ~FILE_ATTR_READONLY;
	}
	info->time_high = 0;
	info->time_low = st.st_mtime;
	info->size_high = 0;
	info->size_low = st.st_size;
	return 1;
}

int dFindClose(void *find)
{
	return 1;
}

int dGetDiskFreeSpace(const unsigned char *path, unsigned long *high, unsigned long *low)
{
	*high = 0;
	*low = 0x7FFFFFFF;
	return 1;
}

unsigned char *dStrCat(unsigned char *dst, const unsigned char *src)
{
	return (unsigned char *)strcat((char *)dst, (const char *)src);
}

unsigned char *dStrCopy(unsigned char *dst, const unsigned char *src)
{
	int i;

	for (i = 0; src[i]; i++)
		dst[i] = src[i];
	dst[i] = 0;
	return dst;
}

unsigned short *dWStrCopy(unsigned short *dst, const unsigned short *src)
{
	int i;

	for (i = 0; src[i]; i++)
		dst[i] = src[i];
	dst[i] = 0;
	return dst;
}

int dStrLength(const unsigned char *s)
{
	int i;

	for (i = 0; s[i]; i++)
		;
	return i;
}

int dWStrLength(const unsigned short *s)
{
	int i;

	for (i = 0; s[i]; i++)
		;
	return i;
}

int dStrCompare(const unsigned char *a, const unsigned char *b)
{
	while (*a == *b) {
		if (*a == 0)
			return 0;
		a++;
		b++;
	}
	if (*a > *b)
		return 1;
	else
		return -1;
}

int dStrCompareInc(const unsigned char *a, const unsigned char *b)
{
	while (*a) {
		if (*a != *b)
			return -1;
		a++;
		b++;
	}
	if (*b == 0)
		return 1;
	else
		return 0;
}

int dStrCompareN(const unsigned char *a, const unsigned char *b, int n)
{
	while (*a == *b && n > 0) {
		if (*a == 0)
			return 0;
		n--;
		a++;
		b++;
	}
	if (n == 0)
		return 0;
	if (*a > *b)
		return 1;
	else
		return -1;
}

int dWStrCompare(const unsigned short *a, const unsigned short *b)
{
	int i;

	for (i = 0; a[i] == b[i]; i++) {
		if (a[i] == 0)
			return 0;
	}
	if (a[i] < b[i])
		return -1;
	else
		return 1;
}

int dWStrCompareN(const unsigned short *a, const unsigned short *b, int n)
{
	int i;

	for (i = 0; a[i] == b[i] && i < n; i++) {
		if (a[i] == 0)
			return 0;
	}
	if (i == n)
		return 0;
	if (a[i] < b[i])
		return -1;
	else
		return 1;
}

/* The two below do not give a length of 0 to the converters, that would take it for "up to the end". */
int dMultiByteStrToWideCharStr(unsigned short *dst, int size, const unsigned char *src)
{
	int len;

	len = strlen((const char *)src);
	if (!len) {
		dst[0] = 0;
		return 0;
	}
	return SJIStoUCS2((unsigned char *)src, len, dst, size);
}

int dWideCharStrToMultiByteStr(unsigned char *dst, int size, const unsigned short *src)
{
	int len;

	for (len = 0; src[len]; len++)
		;
	if (!len) {
		dst[0] = 0;
		return 0;
	}
	/* It writes no end, though MakeShareName() takes dst for a string; MapSharedMem() then ignores that name. */
	return UCS2toSJIS(src, len, dst, size);
}

void dZeroMemory(void *p, unsigned long n)
{
	memset(p, 0, n);
	return;
}

void dFillMemory(void *p, unsigned long n, unsigned char c)
{
	memset(p, c, n);
	return;
}

void dCopyMemory(void *dst, const void *src, unsigned long n)
{
	memcpy(dst, src, n);
	return;
}

void dMoveMemory(void *dst, const void *src, unsigned long n)
{
	memmove(dst, src, n);
	return;
}

void dCopyWtoBMemory(unsigned char *dst, const unsigned short *src, unsigned long n)
{
	unsigned long i;

	for (i = 0; i * 2 < n; i++) {
		dst[i * 2] = src[i] >> 8;
		dst[i * 2 + 1] = src[i];
	}
	return;
}

void dCopyBtoWMemory(unsigned short *dst, const unsigned char *src, unsigned long n)
{
	unsigned char high;
	unsigned char low;
	unsigned long i;

	for (i = 0; i * 2 < n; i++) {
		high = src[i * 2];
		low = src[i * 2 + 1];
		dst[i] = high * 0x100 + low;
	}
}

/* Nothing calls it. */
unsigned long dGetErrorCode()
{
	return 0;
}

unsigned long dConvertErrorCode()
{
	return 0;
}

/* Waits for the lock. Only CAtokFile::Lock() and Unlock() use this and dUnlockFile(), and nothing calls them. */
int dLockFile(void *file, unsigned long offset, unsigned long size)
{
	off_t pos;

	pos = lseek((int)file, 0, SEEK_CUR);
	lseek((int)file, offset, SEEK_SET);
	lockf((int)file, F_LOCK, size);
	lseek((int)file, pos, SEEK_SET);
	return 1;
}

int dUnlockFile(void *file, unsigned long offset, unsigned long size)
{
	off_t pos;

	pos = lseek((int)file, 0, SEEK_CUR);
	lseek((int)file, offset, SEEK_SET);
	lockf((int)file, F_ULOCK, size);
	lseek((int)file, pos, SEEK_SET);
	return 1;
}

/* Gives the local time. */
void dGetSystemTime(_SYSTEMTIME *time)
{
	struct tm *tm;
	time_t now;

	::time(&now);
	tm = localtime(&now);
	time->year = tm->tm_year + 1900;
	time->month = tm->tm_mon + 1;
	time->day_of_week = tm->tm_wday;
	time->day = tm->tm_mday;
	time->hour = tm->tm_hour;
	time->minute = tm->tm_min;
	time->second = tm->tm_sec;
	time->milliseconds = 0;
	return;
}

/* Nothing calls it. The result is wrong: mktime() gives seconds, not ms, and the offset is not that of 1601. */
void dSystemTimeToFileTime(_SYSTEMTIME *time, _FILETIME *file_time)
{
	struct tm tm;
	time_t t;
	long long units;

	tm.tm_sec = time->second;
	tm.tm_min = time->minute;
	tm.tm_hour = time->hour;
	tm.tm_mday = time->day;
	tm.tm_mon = time->month - 1;
	tm.tm_year = time->year - 1900;
	t = mktime(&tm);
	units = (t + 4495772160000LL) * 10000;
	file_time->low = units;
	file_time->high = (unsigned long long)units >> 32;
	return;
}

void *dGetModuleHandle(const char *name)
{
	if (!dStrCompare((const unsigned char *)name, (const unsigned char *)DIC_RESOURCE_NAME))
		return (void *)1; /* dLoadResource() does not look at it */
	return 0;
}

void *dLoadResource(void *module, const char *name)
{
	return (void *)name;
}

void *dLockResource(void *resource)
{
	if (!dStrCompare((const unsigned char *)resource, (const unsigned char *)szResDouble))
		return lpResDouble;
	else if (!dStrCompare((const unsigned char *)resource, (const unsigned char *)szResString))
		return lpResString;
	else if (!dStrCompare((const unsigned char *)resource, (const unsigned char *)szResBlock))
		return lpResBlock;
	else if (!dStrCompare((const unsigned char *)resource, (const unsigned char *)szResCmnHeader))
		return lpResCmnHeader;
	return 0;
}

/* Nothing calls it. */
void dMultipl32(unsigned long a, unsigned long b, unsigned long *high, unsigned long *low)
{
	unsigned long hh;
	unsigned long hl;
	unsigned long lh;
	unsigned long ll;
	unsigned long mid;

	hh = HIWORD(a) * HIWORD(b);
	hl = HIWORD(a) * LOWORD(b);
	lh = LOWORD(a) * HIWORD(b);
	ll = LOWORD(a) * LOWORD(b);
	mid = LOWORD(hl) + LOWORD(lh) + HIWORD(ll);
	*low = LOWORD(ll) + (LOWORD(mid) << 16);
	*high = HIWORD(hl) + hh + HIWORD(lh) + HIWORD(mid);
	return;
}

unsigned char *dStrCopyN(unsigned char *dst, const unsigned char *src, int n)
{
	int i;

	for (i = 0; i < n; i++)
		dst[i] = src[i];
	return dst;
}

void *dLoadLibrary(const char *name)
{
	return dlopen(name, RTLD_LAZY);
}

int dFreeLibrary(void *library)
{
	return dlclose(library) == 0;
}

void *dGetProcAddress(void *library, const char *name)
{
	return dlsym(library, name);
}

/* Gives new memory for each call, that is not cleared; handle is not set. */
int MapSharedMem(void *&handle, void **mem, const char *name, unsigned long size)
{
	*mem = new unsigned char[size];
	if (*mem)
		return 1;
	return 0; /* never reached: `new` does not return 0 */
}

void UnmapSharedMem(void *handle, void *mem)
{
	if (mem)
		delete (unsigned char *)mem;
}
