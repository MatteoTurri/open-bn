/*
 * The system layer: the functions of Windows that the engine needs, on Linux.
 * Unless said otherwise, a result of 0 is a failure.
 */

#ifndef ATOK12ENGINE_SYSTEM_H
#define ATOK12ENGINE_SYSTEM_H

/* The halves of a number, and a 16-bit number from its bytes. */
#define LOBYTE(w) ((unsigned char)(w))
#define HIBYTE(w) ((unsigned char)((unsigned short)(w) >> 8))
#define LOWORD(l) ((unsigned short)(l))
#define HIWORD(l) ((unsigned short)((unsigned long)(l) >> 16))
#define MAKEWORD(lo, hi) ((unsigned short)((lo) | ((hi) << 8)))

/* The access of dOpenFile(). */
#define FILE_READ 0x80000000
#define FILE_WRITE 0x40000000

/* The flags of tagFILEINFO::attr. */
#define FILE_ATTR_READONLY 0x01
#define FILE_ATTR_DIRECTORY 0x10
#define FILE_ATTR_NORMAL 0x80

/* The mode of dSetFilePointer(). */
#define FILE_FROM_BEGIN 0
#define FILE_FROM_END 2

struct tagFILEINFO {
	int valid;
	unsigned long attr;
	unsigned long time_high;
	unsigned long time_low;
	unsigned long size_high;
	unsigned long size_low;
	unsigned long unk_18; /* unused, but part of the layout */
};

struct _SYSTEMTIME {
	unsigned short year;
	unsigned short month;
	unsigned short day_of_week;
	unsigned short day;
	unsigned short hour;
	unsigned short minute;
	unsigned short second;
	unsigned short milliseconds;
};

/* A number of 100 ns units. */
struct _FILETIME {
	unsigned long low;
	unsigned long high;
};

/*
 * uid and gid: whose rights on the file are looked at. For dOpenFile() and dCreateFile() the answer has no effect; a
 * file that is created becomes theirs.
 */
int dOpenFile(const unsigned char *name, unsigned long access, unsigned long share, void **file, unsigned long uid,
    unsigned long gid);
int dCreateFile(const unsigned char *name, void **file, unsigned long uid, unsigned long gid);
int dCloseFile(void *file);
int dSetFilePointer(void *file, unsigned long offset, unsigned long mode, unsigned long *pos);
int dReadFile(void *file, unsigned char *buf, unsigned long size);
int dWriteFile(void *file, const unsigned char *buf, unsigned long size);
int dFlushFileBuf(void *file);
int dSetEndOfFile(void *file);
int dFindFirstFile(const unsigned char *name, tagFILEINFO *info, void **find, unsigned long uid, unsigned long gid);
int dFindClose(void *find);
int dGetDiskFreeSpace(const unsigned char *path, unsigned long *high, unsigned long *low);
int dLockFile(void *file, unsigned long offset, unsigned long size);
int dUnlockFile(void *file, unsigned long offset, unsigned long size);

/* These always return 0: what the error was is not known. */
unsigned long dGetErrorCode();
unsigned long dConvertErrorCode();

void dGetSystemTime(_SYSTEMTIME *time);
void dSystemTimeToFileTime(_SYSTEMTIME *time, _FILETIME *file_time);

/* The resources are in the engine itself; the handle of one is its name. */
void *dGetModuleHandle(const char *name);
void *dLoadResource(void *module, const char *name);
void *dLockResource(void *resource);

void *dLoadLibrary(const char *name);
int dFreeLibrary(void *library);
void *dGetProcAddress(void *library, const char *name);

/* The memory is of this process only. */
int MapSharedMem(void *&handle, void **mem, const char *name, unsigned long size);
void UnmapSharedMem(void *handle, void *mem);

#endif
