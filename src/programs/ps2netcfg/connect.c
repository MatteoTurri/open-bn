/*
 * Starts and stops the connection with the settings in use, with the programs of Linux.
 */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ps2netcfg.h"

#define MAX_ARGS 64

#define DEVICE_SIZE 128

/* The files that tell that the start or the stop of the connection has ended, and that it succeeded. */
static char g_netup_term[] = "/var/tmp/f_netup_term";
static char g_netup_success[] = "/var/tmp/f_netup_success";
static char g_netdown_term[] = "/var/tmp/f_netdown_term";
static char g_netdown_success[] = "/var/tmp/f_netdown_success";

/* Runs a program with the arguments, a list that ends with NULL; returns its exit status, as a signed char: -1 if the
   program cannot run or ends with 255. */
int dolly(const char *path, const char *arg, ...)
{
	char *argv[MAX_ARGS];
	va_list args;
	pid_t pid;
	int status;
	int i;

	i = 0;
	argv[i] = (char *)arg;
	va_start(args, arg);
	while (argv[i++] != NULL) {
		if (i == MAX_ARGS)
			goto error;
		argv[i] = va_arg(args, char *);
	}
	va_end(args);
	status = -1;
	pid = fork();
	if (pid == -1)
		goto error;
	if (pid == 0) {
		execv(path, argv);
		exit(-1);
	}
	if (waitpid(pid, &status, 0) == -1)
		goto error;
	if (!WIFEXITED(status))
		goto error;
	return (char)WEXITSTATUS(status);

error:
	return -1;
}

/* Runs a shell command; returns 0 if it ends with status 0, -1 if it cannot run or fails. A command that a signal ends
   counts as done. */
int system_ex(const char *format, ...)
{
	char command[1024];
	va_list args;
	int status;

	va_start(args, format);
	vsprintf(command, format, args);
	va_end(args);
	status = system(command);
	if (status == -1)
		goto error;
	if (WIFEXITED(status)) {
		if (WEXITSTATUS(status) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

/* Moves the idle timeout from PS2NET_CONF to PPPOE_CONF, once there is a name server. */
static void set_demand(void)
{
	char demand[KEY_LINE_SIZE];
	char nameserver[KEY_LINE_SIZE];

	if (get_line(PS2NET_CONF, KEY_DEMAND, demand) != 0)
		return;
	if (get_line(RESOLV_CONF, "nameserver", nameserver) != 0)
		return;
	del_line(PS2NET_CONF, KEY_DEMAND);
	del_line(PPPOE_CONF, KEY_DEMAND);
	add_line(PPPOE_CONF, demand);
}

/* Gets the password of the settings in use from ps2cpnc. */
static int get_password(char *password)
{
	char line[KEY_LINE_SIZE];
	char command[128];
	char *shared = (char *)-1;
	int id;

	password[0] = '\0';
	if (get_line(PS2NET_CONF, KEY_DEFAULT, line) != 0)
		goto error;
	id = shmget(PASSWORD_SHM_KEY, PASSWORD_SHM_SIZE, IPC_CREAT | 0600);
	if (id == -1)
		goto error;
	shared = shmat(id, NULL, 0);
	if (shared == (char *)-1)
		goto error;
	memset(shared, PASSWORD_SHM_SIZE, 0); /* clears nothing: the last two arguments are swapped */
	/* NOTE: bug: a name longer than 83 characters overflows command */
	sprintf(command, PS2CPNC " -p %s >/dev/null 2>&1", line + strlen(KEY_DEFAULT));
	/* NOTE: bug: command is a format here: a % in the name is taken for a conversion */
	if (system_ex(command) != 0)
		goto error;
	strcpy(password, shared);
	shmdt(shared);
	return 0;

error:
	if (shared != (char *)-1)
		shmdt(shared);
	return -1;
}

/* Runs the network script of Linux with an operation. Unused. */
static int run_network_script(const char *operation)
{
	char command[1024];
	int status;

	sprintf(command, "/etc/rc.d/init.d/network %s", operation);
	status = system(command);
	if (status == -1)
		goto error;
	if (WIFEXITED(status)) {
		if (WEXITSTATUS(status) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

/* Copies the device of the settings in use. */
static int get_device(char *device)
{
	char path[] = PS2NET_CONF;
	char line[128];
	FILE *file;

	file = fopen(path, "r");
	if (file == NULL)
		goto error;
	for (;;) {
		if (fgets(line, sizeof(line), file) == NULL)
			goto error;
		if (strstr(line, KEY_CONNECT) == NULL)
			continue;
		line[strlen(line) - 1] = '\0'; /* NOTE: bug: a last line without a newline loses its last character */
		strcpy(device, line + strlen(KEY_CONNECT));
		fclose(file);
		return 0;
	}

error:
	if (file != NULL)
		fclose(file);
	return -1;
}

/* Starts PPPoE with blank extra options for pppd and pppoe. Unused. */
static int start_pppoe_options(void)
{
	char password[COLUMN_SIZE];
	char command[512];
	char pppd_options[128];
	char pppoe_options[128];

	set_demand();
	if (get_password(password) != 0)
		goto error;
	sprintf(pppd_options, "%s", " ");
	sprintf(pppoe_options, "%s", " ");
	sprintf(command, "/usr/sbin/adsl-start \"%s\" \"%s\"", pppd_options, pppoe_options);
	if (system_ex(command) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Starts PPPoE if ps2cpnc can give the password, which pppd takes from the shared memory. */
static int start_pppoe(void)
{
	char password[COLUMN_SIZE];

	set_demand();
	if (get_password(password) != 0)
		goto error;
	if (dolly("/usr/sbin/adsl-start", "adsl-start", NULL) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Starts the connection of the settings in use. Unused. */
static int connect_default(void)
{
	char device[DEVICE_SIZE];

	if (get_device(device) != 0)
		goto error;
	if (ps2_connect(device) != 0)
		goto error;
	return 0;

error:
	return -1;
}

static int start_eth0(void)
{
	if (dolly("/sbin/ifconfig", "ifconfig", "eth0", "up", NULL) != 0)
		return -1;
	return 0;
}

/* Asks ps2cpnc -c if the settings file changed after it was put in use: 1 if so, 0 if not, -1 on error. */
static int check_modification(const char *name)
{
	pid_t pid;
	int status = -1;
	int ret;

	pid = fork();
	if (pid == -1)
		goto error;
	if (pid == 0) {
		execl(PS2CPNC, "ps2cpnc", "-c", name, NULL);
		exit(-1);
	}
	if (waitpid(pid, &status, 0) == -1)
		goto error;
	if (!WIFEXITED(status))
		goto error;
	ret = WEXITSTATUS(status);
	if (ret == 0)
		return 0;
	if (ret == 1)
		return 1;

error:
	return -1;
}

/* Copies the settings from the disk to the RAM disk, with ps2cpnc -l. */
static int load_settings(void)
{
	pid_t pid;
	int status = -1;

	pid = fork();
	if (pid == -1)
		goto error;
	if (pid == 0) {
		execl(PS2CPNC, "ps2cpnc", "-l", NULL);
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

/* Writes the files of Linux again if the settings in use have changed. */
static int update_settings(void)
{
	char name[KEY_LINE_SIZE];
	char line[KEY_LINE_SIZE];
	int r;

	if (get_line(PS2NET_CONF, KEY_DEFAULT, line) != 0)
		return -1;
	strcpy(name, line + strlen(KEY_DEFAULT));
	r = check_modification(name);
	if (r != 0) {
		if (r == -1)
			return -1;
		if (init() != 0)
			return -1;
		if (load_settings() != 0)
			goto error;
		if (reset_linux_netcfg(name) != 0)
			goto error;
		term();
	}
	return 0;

error:
	term();
	return -1;
}

void clear_netup_flags(void)
{
	unlink(g_netup_term);
	unlink(g_netup_success);
}

/* Tells that the start of the connection has ended, and whether it succeeded. */
int set_netup_flags(int success)
{
	FILE *file;

	if (success == 1) {
		file = fopen(g_netup_success, "w");
		if (file == NULL)
			goto error;
		fclose(file);
	}
	file = fopen(g_netup_term, "w");
	if (file == NULL)
		goto error;
	fclose(file);
	return 0;

error:
	return -1;
}

static void clear_netdown_flags(void)
{
	unlink(g_netdown_term);
	unlink(g_netdown_success);
}

static int set_netdown_flags(int success)
{
	FILE *file;

	if (success == 1) {
		file = fopen(g_netdown_success, "w");
		if (file == NULL)
			goto error;
		fclose(file);
	}
	file = fopen(g_netdown_term, "w");
	if (file == NULL)
		goto error;
	fclose(file);
	return 0;

error:
	return -1;
}

/* Starts the connection of a device, or of the settings in use if name is "default". */
int ps2_connect(const char *name)
{
	char device[DEVICE_SIZE];

	clear_netup_flags();
	if (update_settings() != 0)
		goto error;
	if (check_success_flag() != 0)
		goto error;
	if (start_eth0() != 0)
		goto error;
	if (strcmp(name, "default") == 0) {
		if (get_device(device) != 0)
			goto error;
	} else {
		strcpy(device, name);
	}
	if (strcmp(device, "eth0") == 0) {
		if (dolly("/sbin/ifup", "ifup", "eth0", NULL) != 0)
			goto error;
	} else if (strcmp(device, "pppoe") == 0) {
		if (start_pppoe() != 0)
			goto error;
	} else if (strcmp(device, "ppp") == 0) {
		/* NOTE: bug: the result is ignored: a connection that fails counts as started */
		system_ex("/usr/bin/ps2-ppp-start");
	} else {
		goto error;
	}
	if (set_netup_flags(1) != 0)
		goto error;
	return 0;

error:
	set_netup_flags(0);
	return -1;
}

/* Stops the connection of the settings in use. Unused. */
static int disconnect_default(void)
{
	char device[DEVICE_SIZE];

	if (get_device(device) != 0)
		goto error;
	if (disconnect(device) != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Stops the connection of a device, or of the settings in use if name is "default". */
int disconnect(const char *name)
{
	char device[DEVICE_SIZE];

	clear_netdown_flags();
	if (strcmp(name, "default") == 0) {
		if (get_device(device) != 0)
			goto error;
	} else {
		strcpy(device, name);
	}
	if (strcmp(device, "eth0") == 0) {
		if (dolly("/sbin/ifdown", "ifdown", "eth0", NULL) != 0)
			goto error;
	} else if (strcmp(device, "pppoe") == 0) {
		if (dolly("/usr/sbin/adsl-stop", "adsl-stop", NULL) != 0)
			goto error;
		if (dolly("/sbin/ifdown", "ifdown", "eth0", NULL) != 0)
			goto error;
	} else if (strcmp(device, "ppp") == 0) {
		system_ex("/usr/bin/killall -TERM pppd");
	} else {
		goto error;
	}
	if (set_netdown_flags(1) != 0)
		goto error;
	return 0;

error:
	set_netdown_flags(0);
	return -1;
}
