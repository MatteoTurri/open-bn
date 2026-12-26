/*
 * The functions of ps2cpnc that its files share: the operations of the command line, the access to the settings on
 * Linux and on PFS, and the error code.
 */

#ifndef PS2CPNC_H
#define PS2CPNC_H

#include "protocol.h"

/* The settings are kept in the partition __sysconf and used from LINUX_SETTINGS. */
#define SYSCONF_MOUNT "pfs0:"
#define SYSCONF_PARTITION "hdd0:__sysconf"
#define PFS_SETTINGS SYSCONF_MOUNT "/etc/bnnetwork"

/* The part of the program that failed, the first argument of set_errcode. */
#define ERR_PFS 3

/* The PFS operation that failed, the second argument of set_errcode. */
#define ERR_PFS_INIT 1
#define ERR_PFS_MOUNT 3
#define ERR_PFS_UMOUNT 4
#define ERR_PFS_DOPEN 5
#define ERR_PFS_DCLOSE 6
#define ERR_PFS_DREAD 7
#define ERR_PFS_OPEN 9
#define ERR_PFS_LSEEK 11
#define ERR_PFS_READ 12
#define ERR_PFS_WRITE 13
#define ERR_PFS_GETSTAT 14
#define ERR_PFS_REMOVE 15
#define ERR_PFS_RENAME 16
#define ERR_PFS_SYNC 17
#define ERR_PFS_MKDIR 18
#define ERR_PFS_GETMTIME 19

/* The encrypted files: the bytes of the console key that are used and the errors of the functions that read and write
   them. */
#define CONSOLE_KEY_SIZE 24
#define CRYPT_ENOMEM (-2)
#define CRYPT_ENOKEY (-13)

/* main.c */
int system_ex(const char *format, ...);

/* from_pfs.c */
int read_pfs(const char *name, void **data);
int copy_from_pfs(void);

/* to_pfs.c */
int read_linux(const char *path, void **data, int *size);
int copy_to_pfs(void);
int write_pfs(const char *name);
int remove_pfs(const char *name);
int save_mtime(const char *name);
int check_modification(const char *name);

/* iop.c */
void *AllocSysMemory(int mode, int size, void *addr);
void CpuSuspendIntr(int *state);
void CpuResumeIntr(int state);

/* password.c */
int get_password(const char *name);
int machine_check(const char *name);

/* crypt.c */
int encode(const char *from, const char *to);
int decode(const char *from, const char *to);

/* errcode.c */
void init_errinfo(void);
int get_errcode(void);
void set_errcode(int part, int operation, int error);

#endif
