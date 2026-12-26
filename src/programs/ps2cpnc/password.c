/*
 * What other programs need to know of a settings file on PFS: its password and whether this console can read it.
 */

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#include "config.h"
#include "lib/scepfsd.h"
#include "ps2cpnc.h"

#define SETTINGS_HEADER "<Sony Computer Entertainment Inc.>"

/* Takes the value of the auth_key line out of the text of a settings file, which it modifies. */
static int find_password(char *text, char *password)
{
	line_t columns;
	char *line;
	char *end;

	/* NOTE: bug: read_pfs does not end the text with a NUL, so the search can go past it */
	line = strstr(text, "\nauth_key");
	if (line == NULL)
		goto error;
	line++;
	end = strstr(line, "\n");
	if (end == NULL)
		goto error;
	*end = '\0';
	if (parse(line, &columns) != 0)
		goto error;
	if (get_column(&columns, 1, password) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Reads the password of the settings file name from PFS. */
static int read_password(const char *name, char *password)
{
	iox_dirent_t dirent; /* unused, but part of the layout */
	void *data = NULL;
	int mounted = -1;
	int ret;

	ret = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (ret != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, ret);
		goto error;
	}
	mounted = 0;
	if (read_pfs(name, &data) != 0)
		goto error;
	ret = scepfsUmount(SYSCONF_MOUNT);
	if (ret != 0)
		set_errcode(ERR_PFS, ERR_PFS_UMOUNT, ret);
	if (find_password(data, password) != 0)
		goto error; /* NOTE: bug: mounted is still 0, so pfsd is asked to unmount again, which it refuses */
	free(data);
	return 0;

error:
	if (mounted == 0) {
		ret = scepfsUmount(SYSCONF_MOUNT);
		if (ret != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, ret);
	}
	if (data != NULL)
		free(data);
	return -1;
}

/* Copies the password to the shared memory. */
static int share_password(const char *password)
{
	int id;
	char *shared = (char *)-1;

	id = shmget(PASSWORD_SHM_KEY, PASSWORD_SHM_SIZE, 0);
	if (id == -1)
		goto error;
	shared = shmat(id, NULL, 0);
	if (shared == (char *)-1)
		goto error;
	strcpy(shared, password);
	shmdt(shared);
	return 0;

error:
	return -1;
}

int get_password(const char *name)
{
	char password[COLUMN_SIZE];

	if (read_password(name, password) != 0)
		goto error;
	if (share_password(password) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/*
 * Returns 0 if this console can read the settings file name, encrypted with a key of the console: the text has the
 * header of the settings files.
 */
int machine_check(const char *name)
{
	iox_dirent_t dirent; /* unused, but part of the layout */
	void *data = NULL;
	int mounted = -1;
	int ret;

	if (name == NULL)
		goto error;
	ret = scepfsMount(SYSCONF_MOUNT, SYSCONF_PARTITION, 0, NULL, 0);
	if (ret != 0) {
		set_errcode(ERR_PFS, ERR_PFS_MOUNT, ret);
		goto error;
	}
	mounted = 0;
	if (read_pfs(name, &data) != 0)
		goto error;
	mounted = -1;
	ret = scepfsUmount(SYSCONF_MOUNT);
	if (ret != 0)
		set_errcode(ERR_PFS, ERR_PFS_UMOUNT, ret);
	/* NOTE: bug: the text may not end with a NUL, as in find_password */
	if (strstr(data, SETTINGS_HEADER) == NULL)
		goto error;
	free(data);
	return 0;

error:
	if (mounted == 0) {
		ret = scepfsUmount(SYSCONF_MOUNT);
		if (ret != 0)
			set_errcode(ERR_PFS, ERR_PFS_UMOUNT, ret);
	}
	if (data != NULL)
		free(data);
	return -1;
}
