/*
 * Copies the settings from Linux to PFS, where the .dat files are encrypted, and keeps the date of a PFS file in /etc
 * to see later whether the file has changed.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lib/scepfsd.h"
#include "memcard/scemc.h"
#include "pfs_crypt.h"
#include "ps2cpnc.h"

#define MTIME_KEY "ST_MTIME="
#define MTIME_TEXT_SIZE 100
#define LINE_SIZE 256

/* The dates of iox_stat_t. */
typedef struct {
	/* 0x0 */ signed char reserved;
	/* 0x1 */ signed char sec;
	/* 0x2 */ signed char min;
	/* 0x3 */ signed char hour;
	/* 0x4 */ signed char day;
	/* 0x5 */ signed char month;
	/* 0x6 */ short year;
} PfsDate; /* size = 0x8 */

/* Reads a whole file into a new buffer. */
int read_linux(const char *path, void **data, int *size)
{
	struct stat st;
	char *buf = NULL;
	int fd;
	int n;
	int r;

	fd = open(path, O_RDONLY);
	if (fd == -1)
		goto error;
	if (fstat(fd, &st) != 0)
		goto error;
	buf = malloc(st.st_size);
	if (buf == NULL)
		goto error;
	n = 0;
	while (n != st.st_size) {
		r = read(fd, buf + n, st.st_size - n);
		if (r == -1)
			goto error;
		n += r;
	}
	close(fd);
	*data = buf;
	*size = st.st_size;
	return 0;

error:
	if (fd != -1)
		close(fd);
	if (buf != NULL)
		free(buf);
	return -1;
}

/* Reads a file of the settings on Linux into a new buffer. */
static int read_linux_settings(const char *name, void **data, int *size)
{
	char path[PATH_MAX] = LINUX_SETTINGS "/";

	strcat(path, name);
	return read_linux(path, data, size);
}

static int write_plain(const char *path, const char *data, int size)
{
	int fd;
	int n;
	int r;

	fd = scepfsOpen(path, SCE_WRONLY | SCE_CREAT | SCE_TRUNC, 0777);
	if (fd < 0) {
		set_errcode(ERR_PFS, ERR_PFS_OPEN, fd);
		goto error;
	}
	n = 0;
	while (n != size) {
		r = scepfsWrite(fd, data + n, size - n);
		if (r < 0) {
			set_errcode(ERR_PFS, ERR_PFS_WRITE, r);
			goto error;
		}
		n += r;
	}
	scepfsClose(fd);
	return 0;

error:
	if (fd >= 0)
		scepfsClose(fd);
	return -1;
}

/* Unused: turns the name of a plain ifc or dev file (.cnf) into the name of the encrypted one (.dat). */
static void get_encrypted_name(const char *name, char *encryptedName)
{
	strcpy(encryptedName, name);
	if (strstr(encryptedName, ".cnf") != NULL
	    && (strstr(encryptedName, "ifc") != NULL || strstr(encryptedName, "dev") != NULL)) {
		*strstr(encryptedName, ".cnf") = '\0';
		strcat(encryptedName, ".dat");
	}
}

/* Writes a file of the settings on PFS, encrypted if it is a .dat. */
static int write_pfs_settings(const char *name, void *data, int size)
{
	char path[PATH_MAX] = PFS_SETTINGS "/";

	strcat(path, name);
	if (strstr(name, ".dat") != NULL) {
		if (write_encrypted(path, data, size) < 0)
			goto error;
	} else {
		if (write_plain(path, data, size) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

/* Removes every file of the settings on PFS; makes their directory if there is none. */
static int clear_pfs_settings(void)
{
	iox_dirent_t entry;
	int dir;
	int r;

	dir = scepfsDopen(PFS_SETTINGS);
	if (dir == -ENOENT) {
		r = scepfsMkdir(PFS_SETTINGS, 0777);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_MKDIR, r);
			goto error;
		}
	} else {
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
			if (strcmp(entry.name, ".") != 0 && strcmp(entry.name, "..") != 0) {
				char path[1024] = PFS_SETTINGS "/";

				strcat(path, entry.name);
				r = scepfsRemove(path);
				if (r != 0) {
					set_errcode(ERR_PFS, ERR_PFS_REMOVE, r);
					goto error;
				}
			}
		}
	}
	if (dir >= 0) {
		r = scepfsDclose(dir);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_DCLOSE, r);
			goto error;
		}
	}
	return 0;

error:
	if (dir >= 0) {
		r = scepfsDclose(dir);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_DCLOSE, r);
			goto error; /* NOTE: bug: closes dir again, forever if it keeps failing */
		}
	}
	return -1;
}

/* Replaces the settings on PFS with those on Linux. */
int copy_to_pfs(void)
{
	void *data;
	int size;
	int mounted = -1;
	DIR *dir = NULL;
	struct dirent *entry;
	int r;

	r = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, r);
		goto error;
	}
	mounted = 0;
	if (clear_pfs_settings() != 0)
		goto error;
	dir = opendir(LINUX_SETTINGS);
	if (dir == NULL)
		goto error;
	while ((entry = readdir(dir)) != NULL) {
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
			continue;
		if (read_linux_settings(entry->d_name, &data, &size) != 0)
			goto error;
		if (write_pfs_settings(entry->d_name, data, size) != 0)
			goto error;
		free(data);
	}
	if (dir != NULL) { /* redundant as written */
		if (closedir(dir) != 0)
			goto error;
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
	if (dir != NULL) {
		if (closedir(dir) != 0)
			goto error; /* NOTE: bug: closes dir again, forever if it keeps failing */
	}
	if (mounted == 0) {
		r = scepfsUmount(SYSCONF_MOUNT);
		if (r != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
	}
	return -1;
}

/* Copies one file of the settings from Linux to PFS: writes it as tmp-<name>, then renames it. */
int write_pfs(const char *name)
{
	char tmpName[PATH_MAX] = "tmp-";
	char path[PATH_MAX] = PFS_SETTINGS "/";
	char tmpPath[PATH_MAX] = PFS_SETTINGS "/";
	void *data = NULL;
	int size;
	int mounted = -1;
	int dir;
	int r;

	strcat(path, name);
	strcat(tmpName, name);
	strcat(tmpPath, tmpName);
	r = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, r);
		goto error;
	}
	mounted = 0;
	dir = scepfsDopen(PFS_SETTINGS);
	if (dir == -ENOENT) {
		r = scepfsMkdir(PFS_SETTINGS, 0777);
		if (r != 0) {
			set_errcode(ERR_PFS, ERR_PFS_MKDIR, r);
			goto error;
		}
	} else {
		if (dir < 0) {
			set_errcode(ERR_PFS, ERR_PFS_DOPEN, dir);
			goto error;
		}
		scepfsDclose(dir);
	}
	if (read_linux_settings(name, &data, &size) != 0)
		goto error;
	if (write_pfs_settings(tmpName, data, size) != 0)
		goto error;
	r = scepfsSync(SYSCONF_MOUNT, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_SYNC, r);
		goto error;
	}
	r = scepfsRename(tmpPath, path);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_RENAME, r);
		goto error;
	}
	r = scepfsSync(SYSCONF_MOUNT, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_SYNC, r);
		goto error;
	}
	free(data);
	data = NULL;
	r = scepfsUmount(SYSCONF_MOUNT);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
		goto error;
	}
	return 0;

error:
	if (data != NULL)
		free(data);
	if (mounted == 0) {
		r = scepfsUmount(SYSCONF_MOUNT);
		if (r != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
	}
	return -1;
}

/* Removes one file of the settings from PFS. */
int remove_pfs(const char *name)
{
	char path[PATH_MAX] = PFS_SETTINGS "/";
	int mounted = -1;
	int r;

	strcat(path, name);
	r = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, r);
		goto error;
	}
	mounted = 0;
	r = scepfsRemove(path);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_REMOVE, r);
		goto error;
	}
	r = scepfsSync(SYSCONF_MOUNT, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_SYNC, r);
		goto error;
	}
	r = scepfsUmount(SYSCONF_MOUNT);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
		goto error;
	}
	return 0;

error:
	if (mounted == 0) {
		r = scepfsUmount(SYSCONF_MOUNT);
		if (r != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, r);
	}
	return -1;
}

/* Copies the first line of a file that starts with key into line (LINE_SIZE bytes), without its newline. Lines that
   start with '#' are comments. */
static int find_line(const char *path, const char *key, char *line)
{
	FILE *fp;

	fp = fopen(path, "r");
	if (fp == NULL)
		goto error;
	while (1) {
		if (fgets(line, LINE_SIZE, fp) == NULL)
			goto error;
		if (*line == '#' || *line == '\n')
			continue;
		if (strncmp(key, line, strlen(key)) == 0)
			break;
	}
	line[strlen(line) - 1] = '\0';
	fclose(fp);
	return 0;

error:
	if (fp != NULL)
		fclose(fp);
	return -1;
}

/* Writes the date of a file of the settings on PFS as the line that save_mtime keeps. */
static int get_mtime(const char *name, char *text)
{
	char path[PATH_MAX] = PFS_SETTINGS "/";
	iox_stat_t stat;
	PfsDate *mtime;
	int r;

	r = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, r);
		goto error;
	}
	strcat(path, name);
	r = scepfsGetstat(path, &stat);
	scepfsUmount(SYSCONF_MOUNT);
	if (r != 0) {
		set_errcode(ERR_PFS, ERR_PFS_GETMTIME, r);
		goto error;
	}
	mtime = (PfsDate *)stat.mtime;
	/* NOTE: bug: %hhd keeps only the low byte of the year */
	sprintf(text, MTIME_KEY "%hhd/%hhd/%hhd/%hhd/%hhd/%hd", mtime->year, mtime->month, mtime->day, mtime->hour,
	    mtime->min, mtime->sec);
	return 0;

error:
	return -1;
}

/* Keeps the date of a file of the settings on PFS in the file of /etc with the same name. */
int save_mtime(const char *name)
{
	char text[MTIME_TEXT_SIZE];
	char path[PATH_MAX] = "/etc/";
	FILE *fp;

	if (get_mtime(name, text) != 0)
		return -1;
	strcat(path, name);
	fp = fopen(path, "w");
	if (fp == NULL)
		return -1;
	fprintf(fp, "%s\n", text);
	fclose(fp);
	sync();
	return 0;
}

/* Returns 1 if a file of the settings on PFS has another date than the one save_mtime kept, or none was kept, 0 if it
   has the same, -1 on error. */
int check_modification(const char *name)
{
	char text[MTIME_TEXT_SIZE];
	char savedText[MTIME_TEXT_SIZE];
	char path[PATH_MAX] = "/etc/";

	if (get_mtime(name, text) != 0)
		return -1;
	strcat(path, name);
	/* NOTE: bug: find_line writes up to LINE_SIZE bytes, more than savedText has */
	if (find_line(path, MTIME_KEY, savedText) != 0)
		strcpy(savedText, "dummy string");
	return strcmp(text, savedText) != 0;
}
