/*
 * Reads a settings file and writes the configuration files of Linux for its type of connection.
 */

#include <arpa/inet.h>
#include <limits.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ps2netcfg.h"

/* The device of a connection, the value of KEY_CONNECT. */
typedef enum {
	DEVICE_ETH0,
	DEVICE_PPPOE,
	DEVICE_PPP,
	DEVICE_UNKNOWN,
} device_t;

/* Exists if reset_linux_netcfg wrote all the files of Linux. */
static char g_success_flag[] = "/etc/ps2net.flag";

static device_t get_device_type(config_t *settings)
{
	char type[COLUMN_SIZE];
	line_t *line;

	if (get_string(settings, "type", 1, type) != 0)
		return DEVICE_UNKNOWN;
	if (strcmp(type, "eth") == 0 || strcmp(type, "nic") == 0)
		return DEVICE_ETH0;
	if (strcmp(type, "ppp") != 0)
		return DEVICE_UNKNOWN;
	if (find_line(settings, "pppoe", &line) == 0)
		return DEVICE_PPPOE;
	return DEVICE_PPP;
}

/* Copies the second value of the interface line, which must not be empty. Unused. */
static int get_interface(const char *path, char *value)
{
	static config_t settings;
	line_t *line;

	if (read_config(path, &settings) != 0)
		goto error;
	if (find_line(&settings, "interface", &line) != 0)
		goto error;
	if (strlen(line->column[2]) == 0)
		goto error;
	strcpy(value, line->column[2]);
	return 0;

error:
	return -1;
}

/* Reads the settings file name, from its directory on the RAM disk, without its first "type" line, the one of the
   [device] section. */
static int read_settings(const char *name, config_t *settings)
{
	static config_t config;
	char cwd[PATH_MAX];

	memset(cwd, 0, sizeof(cwd));
	if (getcwd(cwd, sizeof(cwd)) == NULL)
		goto error;
	if (chdir(LINUX_SETTINGS) != 0)
		goto error;
	if (read_config(name, &config) != 0)
		goto error;
	if (delete_line(&config, "type") != 0)
		goto error;
	*settings = config;
	if (cwd[0] != '\0') /* redundant as written */
		chdir(cwd);
	return 0;

error:
	if (cwd[0] != '\0')
		chdir(cwd);
	return -1;
}

static int set_success_flag(void)
{
	FILE *file;
	int ret;

	file = fopen(g_success_flag, "w");
	if (file != NULL) {
		fclose(file);
		ret = 0;
	} else {
		ret = -1;
	}
	return ret;
}

int check_success_flag(void)
{
	if (access(g_success_flag, F_OK) != 0)
		return -1;
	return 0;
}

static int clear_success_flag(void)
{
	unlink(g_success_flag);
	return 0;
}

static int write_ps2net_conf(const char *name, const char *device)
{
	char path[] = PS2NET_CONF;
	FILE *file;

	file = fopen(path, "w");
	if (file == NULL)
		goto error;
	fprintf(file, KEY_DEFAULT "%s\n", name);
	fprintf(file, KEY_CONNECT "%s\n", device);
	if (g_f_idle_nodns == 1)
		fprintf(file, KEY_DEMAND "=%s\n", g_idle_timeout);
	fclose(file);
	return 0;

error:
	return -1;
}

/* Puts the settings file name in use. */
static int set_ps2net_conf(const char *name, device_t type)
{
	char device[32];

	switch (type) {
	case DEVICE_ETH0:
		strcpy(device, "eth0");
		break;
	case DEVICE_PPPOE:
		strcpy(device, "pppoe");
		break;
	case DEVICE_PPP:
		strcpy(device, "ppp");
		break;
	}
	if (write_ps2net_conf(name, device) != 0)
		return -1;
	return 0;
}

/* Keeps the date of the settings file, with ps2cpnc -S, so that later changes are seen. */
static int save_mtime(const char *name)
{
	pid_t pid;
	int status = -1;

	pid = fork();
	if (pid == -1)
		goto error;
	if (pid == 0) {
		execl(PS2CPNC, "ps2cpnc", "-S", name, NULL);
		exit(-1);
	}
	if (waitpid(pid, &status, 0) == -1)
		goto error;
	if (!WIFEXITED(status))
		goto error;
	if (WEXITSTATUS(status) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Writes the configuration files of Linux from the settings file name. */
int reset_linux_netcfg(const char *name)
{
	static config_t settings;
	device_t type;

	if (can_use_netcfg() != 0)
		goto error;
	if (read_settings(name, &settings) != 0)
		goto error;
	type = get_device_type(&settings);
	if (type == DEVICE_UNKNOWN)
		goto error;
	if (clear_success_flag() != 0)
		goto error;
	sync();
	switch (type) {
	case DEVICE_ETH0:
		if (reset_eth(&settings) != 0)
			goto error;
		break;
	case DEVICE_PPPOE:
		if (reset_pppoe(&settings) != 0)
			goto error;
		break;
	case DEVICE_PPP:
		if (reset_narrow(&settings) != 0)
			goto error;
		break;
	}
	if (set_ps2net_conf(name, type) != 0)
		goto error;
	sync();
	if (set_success_flag() != 0)
		goto error;
	sync();
	if (save_mtime(name) != 0)
		goto error;
	sync();
	return 0;

error:
	return -1;
}

/* Checks that an address can be the one of a host: not in the networks 0 and 127, nor the address or the broadcast
   address of its own network. */
static int check_address(const char *address, const char *netmask)
{
	struct in_addr addr = { 0 };
	struct in_addr mask = { 0 };

	if (inet_aton(address, &addr) == 0)
		goto error;
	addr.s_addr = ntohl(addr.s_addr);
	if (inet_aton(netmask, &mask) == 0)
		goto error;
	mask.s_addr = ntohl(mask.s_addr);
	if ((addr.s_addr >> 24) == 0)
		goto error;
	if ((addr.s_addr & ~mask.s_addr) == ~mask.s_addr)
		goto error;
	if ((addr.s_addr >> 24) == 127)
		goto error;
	if ((addr.s_addr & mask.s_addr) == addr.s_addr)
		goto error;
	return 0;

error:
	return -1;
}

/* Checks the fixed address of the settings file name, if it has one. */
int check_ip_address(const char *name)
{
	static config_t settings;
	char address[COLUMN_SIZE];
	char netmask[COLUMN_SIZE];
	device_t type;
	int r;

	if (read_settings(name, &settings) != 0)
		goto error;
	type = get_device_type(&settings);
	if (type == DEVICE_ETH0 || type == DEVICE_PPPOE) {
		r = isdhcp(&settings);
		if (r == -1)
			goto error; /* NOTE: bug: PPPoE settings have neither line, so they always fail */
		if (r != 1) {
			if (get_string(&settings, "address", 1, address) != 0)
				goto error;
			if (get_string(&settings, "netmask", 1, netmask) != 0)
				goto error;
			if (check_address(address, netmask) != 0)
				goto error;
		}
	}
	return 0;

error:
	return -1;
}
