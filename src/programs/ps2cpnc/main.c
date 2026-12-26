/*
 * The program ps2cpnc keeps the network settings of the console in the partition __sysconf of the disk, and copies them
 * from and to the directory of Linux where ps2netcfg uses them. One option, one operation (run_command).
 */

#include <alloca.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>

#include "lib/scepfsd.h"
#include "lib/sysmips.h"
#include "ps2cpnc.h"

#define STACK_LIMIT (8 * 1024 * 1024)
#define PAGE_SIZE 4096

/* Unused. */
static void usage(void)
{
	printf("au\n");
}

/* Runs a shell command; returns 0 if it ends with status 0, -1 if it cannot run or fails. A command that a signal ends
   counts as done. */
int system_ex(const char *format, ...)
{
	char command[2048];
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

static int run_command(int argc, char **argv)
{
	int flags;
	int option;
	int r;

	/* NOTE: bug: argv[2] is NULL when the name is attached to the option (-wname) */
	opterr = 0;
	option = getopt(argc, argv, "lsp:w:e:E:D:c:S:m:");
	if (option == -1)
		return -1;
	sysmips(MIPS_TASKFLAGS, 0, &flags);
	sysmips(MIPS_TASKFLAGS, 1, 0);
	switch (option) {
	case 'l':
		r = copy_from_pfs();
		break;
	case 's':
		r = copy_to_pfs();
		break;
	case 'p':
		r = get_password(argv[2]);
		break;
	case 'm':
		r = machine_check(argv[2]);
		break;
	case 'w':
		r = write_pfs(argv[2]);
		break;
	case 'e':
		r = remove_pfs(argv[2]);
		break;
	case 'E':
		if (argc != 4)
			return -1;
		r = encode(argv[2], argv[3]);
		break;
	case 'D':
		if (argc != 4)
			return -1;
		r = decode(argv[2], argv[3]);
		break;
	case 'c':
		return check_modification(argv[2]);
	case 'S':
		r = save_mtime(argv[2]);
		break;
	case ':':
	case '?':
	default:
		return -1;
	}
	if (r != 0)
		return -1;
	sysmips(MIPS_TASKFLAGS, 1, flags);
	return 0;
}

int main(int argc, char **argv)
{
	struct rlimit limit;
	int r;

	init_errinfo();
	openlog("ps2cpnc", LOG_PERROR, LOG_USER);
	srand(time(NULL));
	/* NOTE: bug: the product overflows and the quotient is 0 or -1, so the stack never moves */
	alloca(rand() * PAGE_SIZE / RAND_MAX);
	getrlimit(RLIMIT_STACK, &limit);
	limit.rlim_cur = STACK_LIMIT;
	setrlimit(RLIMIT_STACK, &limit);
	setenv("PATH", "/sbin:/bin:/usr/sbin:/usr/bin", 1);
	r = scepfsInit();
	if (r != 0)
		set_errcode(ERR_PFS, ERR_PFS_INIT, r);
	else
		r = run_command(argc, argv);
	scepfsExit();
	closelog();
	return r;
}
