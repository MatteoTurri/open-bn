/*
 * Makes and removes the RAM disk that holds the settings files while the network is configured. A lock file, whose name
 * has the id of the process that took it, reserves ps2netcfg to one program; nothing takes it.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <linux/fs.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "ps2netcfg.h"

#define LOCK_DIR "/var/ps2/lock"
#define LOCK_SUFFIX ".ps2netcfg" /* after the process id */

#define RAMDISK "/dev/ramdisk"

/* The results of find_lock and find_process, which give -1 on error. */
#define FOUND 1
#define NOT_FOUND 2

/* Copies the name of the lock file, empty if there is none. */
static int find_lock(char *name)
{
	DIR *dir;
	struct dirent *entry;
	int ret = -1;

	name[0] = '\0';
	dir = opendir(LOCK_DIR);
	if (dir == NULL)
		goto end;
	while ((entry = readdir(dir)) != NULL) {
		if (strstr(entry->d_name, LOCK_SUFFIX) != NULL) {
			strcpy(name, entry->d_name);
			ret = FOUND;
			goto end;
		}
	}
	ret = NOT_FOUND;

end:
	if (dir != NULL)
		closedir(dir);
	return ret;
}

static int remove_lock(const char *name)
{
	char path[PATH_MAX] = LOCK_DIR "/";

	strcat(path, name);
	if (unlink(path) != 0)
		return -1;
	return 0;
}

/* Returns the process id in the name of a lock file, -1 if there is none. */
static int get_lock_pid(const char *name)
{
	int pid;

	pid = atoi(name);
	if (pid > 1)
		return pid;
	return -1;
}

/* Searches the process whose id is in the name of a lock file. */
static int find_process(const char *name)
{
	char path[PATH_MAX] = "/proc/";
	char *p;
	DIR *dir;

	strcat(path, name);
	p = strchr(path, '.');
	if (p == NULL)
		goto error;
	*p = '\0';
	dir = opendir(path);
	if (dir == NULL) {
		if (errno == ENOENT)
			return NOT_FOUND;
		goto error;
	}
	closedir(dir);
	return FOUND;

error:
	return -1;
}

/* Takes the lock for the parent process, also from a process that has ended. Unused. */
static int lock(void)
{
	char name[PATH_MAX];
	char path[PATH_MAX];
	int fd;
	int r;

	r = find_lock(name);
	if (r == -1)
		goto error;
	if (r != NOT_FOUND) {
		r = find_process(name);
		if (r == -1)
			goto error;
		if (r == FOUND)
			goto error;
		if (remove_lock(name) != 0)
			goto error;
	}
	sprintf(path, LOCK_DIR "/%d" LOCK_SUFFIX, getppid());
	fd = open(path, O_RDWR | O_CREAT | O_TRUNC | O_EXCL, S_IRUSR | S_IWUSR);
	if (fd == -1)
		goto error;
	close(fd);
	return 0;

error:
	return -1;
}

/* Removes the lock if it is of the parent process. Unused. */
static int unlock(void)
{
	char name[PATH_MAX];
	int r;

	r = find_lock(name);
	if (r == -1)
		goto error;
	if (r != NOT_FOUND) {
		if (getppid() != get_lock_pid(name))
			goto error;
		if (remove_lock(name) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

/* Always returns 0: nothing prevents the use of the program. */
int can_use_netcfg(void)
{
	char line[256]; /* unused, but part of the layout */

	return 0;
}

/* Unmounts the RAM disk and frees its memory. */
static void remove_ramdisk(void)
{
	int fd;

	umount(RAMDISK_MOUNT);
	fd = open(RAMDISK, O_RDWR);
	ioctl(fd, BLKFLSBUF);
	close(fd);
}

static int make_ramdisk(void)
{
	if (mkdir("/var/ps2", S_IRWXU) != 0 && errno != EEXIST)
		goto error;
	if (mkdir(RAMDISK_MOUNT, S_IRWXU) != 0 && errno != EEXIST)
		goto error;
	if (system_ex("/sbin/mke2fs -m0 -b 1024 " RAMDISK " 512 >/dev/null 2>&1") != 0)
		goto error;
	if (mount(RAMDISK, RAMDISK_MOUNT, "ext2", 0, NULL) != 0)
		goto error;
	rmdir(RAMDISK_MOUNT "/lost+found");
	return 0;

error:
	remove_ramdisk();
	return -1;
}

int init(void)
{
	if (make_ramdisk() != 0)
		return -1;
	return 0;
}

int term(void)
{
	remove_ramdisk();
	return 0;
}

/* Removes the RAM disk and the lock of any process; name is not used. */
int force_unlock(const char *name)
{
	char lock_name[PATH_MAX];
	int r;

	remove_ramdisk();
	r = find_lock(lock_name);
	if (r == -1)
		goto error;
	if (r != NOT_FOUND) {
		if (remove_lock(lock_name) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}
