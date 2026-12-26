/*
 * The program ps2netcfg sets the network of the console up and down: it writes the configuration files of Linux from
 * the settings that ps2cpnc keeps, and starts and stops the connection. One option, one operation (run_command).
 */

#include <alloca.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>

#include "ps2netcfg.h"

#define STACK_LIMIT (8 * 1024 * 1024)
#define PAGE_SIZE 4096

#define EXIT_CANCELED 101

/* Checks that this console can read the settings in use, which are encrypted for one console. If not, they are no
   longer in use and the start of the connection counts as failed. */
static int check_machine(void)
{
	char line[KEY_LINE_SIZE];

	clear_netup_flags();
	if (get_line(PS2NET_CONF, KEY_DEFAULT, line) != 0)
		goto error;
	if (dolly(PS2CPNC, "ps2cpnc", "-m", line + strlen(KEY_DEFAULT), NULL) != 0)
		goto error;
	return 0;

error:
	unlink(PS2NET_CONF);
	set_netup_flags(0);
	return -1;
}

static int run_command(int argc, char **argv)
{
	int option;

	/* NOTE: bug: argv[2] is NULL when the name is attached to the option (-rname) */
	opterr = 0;
	option = getopt(argc, argv, "itf:r:C:c:d:u");
	if (option == -1)
		goto error;
	switch (option) {
	case 'i':
		if (init() != 0)
			goto error;
		break;
	case 't':
		if (term() != 0)
			goto error;
		break;
	case 'f':
		if (force_unlock(argv[2]) != 0)
			goto error;
		break;
	case 'r':
		if (reset_linux_netcfg(argv[2]) != 0)
			goto error;
		break;
	case 'C':
		if (check_ip_address(argv[2]) != 0)
			goto error;
		break;
	case 'c':
		if (argc == 4 && strcmp(argv[3], "mc") == 0) {
			if (check_machine() != 0)
				goto error;
		}
		if (ps2_connect(argv[2]) != 0)
			goto error;
		break;
	case 'd':
		if (disconnect(argv[2]) != 0)
			goto error;
		break;
	case 'u':
		if (can_use_netcfg() != 0)
			goto error;
		break;
	case ':':
	case '?':
	default:
		goto error;
	}
	return 0;

error:
	return -1;
}

/* Handler of SIGTERM: stops what the connection has started and ends the program. */
static void cancel(int sig)
{
	system("/opt0/bn/netconf/netcancel.sh");
	exit(EXIT_CANCELED);
}

int main(int argc, char **argv)
{
	struct rlimit limit;
	int r;

	srand(time(NULL));
	/* NOTE: bug: the product overflows and the quotient is 0 or -1, so the stack never moves */
	alloca(rand() * PAGE_SIZE / RAND_MAX);
	getrlimit(RLIMIT_STACK, &limit);
	limit.rlim_cur = STACK_LIMIT;
	setrlimit(RLIMIT_STACK, &limit);
	setenv("PATH", "/sbin:/bin:/usr/sbin:/usr/bin", 1);
	signal(SIGTERM, cancel);
	openlog("ps2netcfg", LOG_PERROR, LOG_USER);
	r = run_command(argc, argv);
	closelog();
	return r;
}
