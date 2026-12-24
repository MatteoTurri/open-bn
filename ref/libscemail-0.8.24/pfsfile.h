/*
 * Files and directories of a PFS partition, with the interface of stdio,
 * dirent and stat. The functions on directories and pfs_remove() put the
 * prefix of get_dir_prefix() before a path without a device ("pfs0:").
 */

#ifndef __PFSFILE_H__
#define __PFSFILE_H__

#include <sys/types.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PFS_BUFSIZE	2048

/* Whether a path starts with a device ("pfs0:") */
#define PFS_HAS_DEVICE(path) \
	(!strncmp(path, "pfs", 3) && isdigit((path)[3]) && (path)[4] == ':')

/* The type of a file in PFSStat.mode */
#define PFS_IFMT	0xf000
#define PFS_IFDIR	0x1000
#define PFS_IFREG	0x2000

#define PFS_ISDIR(mode)	(((mode) & PFS_IFMT) == PFS_IFDIR)
#define PFS_ISREG(mode)	(((mode) & PFS_IFMT) == PFS_IFREG)

typedef struct _PFSFile	PFSFile;
typedef struct _PFSDir	PFSDir;
typedef struct _PFSStat	PFSStat;

struct _PFSFile
{
	/* 0x0000 */ char read_buf[PFS_BUFSIZE];
	/* 0x0800 */ char write_buf[PFS_BUFSIZE];
	/* 0x1000 */ int fd;
	/* 0x1004 */ char *path;
	/* 0x1008 */ int flags;	/* unused, but part of the layout */
	/* 0x100C */ char *read_ptr;
	/* 0x1010 */ int read_count;
	/* 0x1014 */ int write_count;
	/* 0x1018 */ long pos;
	/* 0x101C */ int is_tmpfile; /* removed by pfs_fclose() */
}; /* size = 0x1020 */

struct _PFSDir
{
	/* 0x000 */ int fd;
	/* 0x004 */ char name[256];
}; /* size = 0x104 */

struct _PFSStat
{
	/* 0x00 */ unsigned int mode;
	/* 0x04 */ unsigned int size;
	/* 0x08 */ time_t atime;
	/* 0x0C */ time_t mtime;
	/* 0x10 */ time_t ctime;
}; /* size = 0x14 */

PFSFile *pfs_fopen	(const char *path, const char *mode);
PFSFile *pfs_fdopen	(int fd, const char *mode);
PFSFile *pfs_fopen_tmpfile	(const char *path, const char *mode);
int	 pfs_fclose	(PFSFile *fp);
int	 pfs_fgetc	(PFSFile *fp);
int	 pfs_fputc	(int c, PFSFile *fp);
char	*pfs_fgets	(char *buf, int size, PFSFile *fp);
int	 pfs_fputs	(const char *str, PFSFile *fp);
int	 pfs_fprintf	(PFSFile *fp, const char *format, ...);
int	 pfs_ungetc	(int c, PFSFile *fp);
size_t	 pfs_fread	(void *ptr, size_t size, size_t nmemb, PFSFile *fp);
size_t	 pfs_fwrite	(const void *ptr, size_t size, size_t nmemb, PFSFile *fp);
int	 pfs_fseek	(PFSFile *fp, long offset, int whence);
long	 pfs_ftell	(PFSFile *fp);
void	 pfs_rewind	(PFSFile *fp);
int	 pfs_ferror	(PFSFile *fp);
int	 pfs_fflush	(PFSFile *fp);

int	 pfs_set_patmargin	(int margin);
int	 pfs_alloc	(int size);

int	 pfs_chdir	(const char *path);
int	 pfs_mkdir	(const char *path, int mode);
int	 pfs_rmdir	(const char *path);
int	 pfs_rename	(const char *oldpath, const char *newpath);
int	 pfs_stat	(const char *path, PFSStat *buf);
int	 pfs_unlink	(const char *path);
int	 pfs_remove	(const char *path);

PFSDir	*pfs_opendir	(const char *path);
char	*pfs_readdir	(PFSDir *dir);
int	 pfs_closedir	(PFSDir *dir);

#ifdef __cplusplus
}
#endif

#endif /* __PFSFILE_H__ */
