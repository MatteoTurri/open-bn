/*
 * Copies the settings from PFS to Linux, where the encrypted files (.dat) arrive decrypted.
 */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "lib/scepfsd.h"
#include "memcard/scemc.h"
#include "pfs_crypt.h"
#include "ps2cpnc.h"

/* Unused: turns the name of an encrypted ifc or dev file (.dat) into the name of the plain one (.cnf). */
static void get_plain_name(const char *name, char *plainName)
{
	strcpy(plainName, name);
	if (strstr(plainName, ".dat") != NULL
	    && (strstr(plainName, "ifc") != NULL || strstr(plainName, "dev") != NULL)) {
		*strstr(plainName, ".dat") = '\0';
		strcat(plainName, ".cnf");
	}
}

static int write_linux(const char *name, const void *data, int size)
{
	char path[PATH_MAX] = LINUX_SETTINGS "/";
	int fd;
	int r;

	strcat(path, name);
	fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0600);
	if (fd == -1)
		goto error;
	r = write(fd, data, size);
	if (r == -1 || r != size)
		goto error;
	close(fd);
	return 0;

error:
	if (fd != -1)
		close(fd);
	return -1;
}

/* Reads a whole file of PFS into a new buffer. */
static int read_plain(const char *path, void **data)
{
	iox_stat_t stat;
	int fd = -1;
	char *buf = NULL;
	int n;
	int r;

	*data = NULL;
	r = scepfsGetstat(path, &stat);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_GETSTAT, r);
		goto error;
	}
	buf = malloc(stat.size);
	if (buf == NULL)
		goto error;
	fd = scepfsOpen(path, SCE_RDONLY);
	if (fd < 0) {
		set_errcode(ERR_PFS, ERR_PFS_OPEN, fd);
		goto error;
	}
	n = 0;
	while (n != stat.size) {
		r = scepfsRead(fd, buf + n, stat.size - n);
		if (r < 0) {
			set_errcode(ERR_PFS, ERR_PFS_READ, r);
			goto error;
		}
		n += r;
	}
	scepfsClose(fd);
	*data = buf;
	return 0;

error:
	if (fd >= 0)
		scepfsClose(fd);
	if (buf != NULL)
		free(buf);
	return -1;
}

/* Reads a file of the settings on PFS into a new buffer, decrypted if it is a .dat. */
int read_pfs(const char *name, void **data)
{
	char path[PATH_MAX] = PFS_SETTINGS "/";

	strcat(path, name);
	if (strstr(name, ".dat") != NULL) {
		if (read_encrypted(path, data) < 0)
			goto error;
	} else {
		if (read_plain(path, data) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

static int clear_linux_settings(void)
{
	system("/bin/rm -f " LINUX_SETTINGS "/* 1>/dev/null 2>/dev/null");
	if (system_ex("/bin/mkdir -p " LINUX_SETTINGS " 1>/dev/null 2>/dev/null") != 0)
		return -1;
	return 0;
}

/* Replaces the settings on Linux with those on PFS, and removes from PFS what an interrupted write_pfs left. */
int copy_from_pfs(void)
{
	iox_dirent_t entry;
	char path[PATH_MAX];
	void *data;
	int dir = -1;
	int mounted = -1;
	int r;

	if (clear_linux_settings() != 0)
		goto error;
	r = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, r);
		goto error;
	}
	mounted = 0;
	dir = scepfsDopen(PFS_SETTINGS);
	if (dir != -ENOENT) {
		if (dir < 0) {
			set_errcode(ERR_PFS, ERR_PFS_DOPEN, dir);
			goto error;
		}
		while (1) {
			r = scepfsDread(dir, &entry);
			if (r < 0) {
				set_errcode(ERR_PFS, ERR_PFS_DREAD, r);
				goto error;
			}
			if (r == 0)
				break;
			if (strcmp(entry.name, ".") == 0 || strcmp(entry.name, "..") == 0)
				continue;
			if (strstr(entry.name, "tmp-") != NULL) {
				strcpy(path, PFS_SETTINGS "/");
				strcat(path, entry.name);
				r = scepfsRemove(path);
				if (r != 0)
					set_errcode(ERR_PFS, ERR_PFS_REMOVE, r);
				continue;
			}
			if (read_pfs(entry.name, &data) != 0)
				goto error;
			if (write_linux(entry.name, data, entry.stat.size) != 0)
				goto error;
			free(data);
		}
	}
	if (dir >= 0) {
		r = scepfsDclose(dir);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_DCLOSE, r);
			goto error;
		}
	}
	if (mounted == 0) { /* redundant as written */
		r = scepfsUmount(SYSCONF_MOUNT);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
			goto error;
		}
	}
	return 0;

error:
	/* NOTE: bug: dir is closed already if it was scepfsUmount that failed */
	if (dir >= 0) {
		r = scepfsDclose(dir);
		if (r != 0)
			set_errcode(ERR_PFS, ERR_PFS_DCLOSE, r);
	}
	if (mounted == 0) {
		r = scepfsUmount(SYSCONF_MOUNT);
		if (r != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
	}
	return -1;
}
