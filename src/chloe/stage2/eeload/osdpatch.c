/*
 * LoadExecPS2 for the ROM's OSDSYS: appends the arguments OSDSYS was started
 * with to the program's own, skipping the path in OSD_ARGV[0]. It is a program of
 * its own, linked at the address EELOAD copies it to.
 */

#define LOADEXEC_MAXARGS    16

#define SYS_LOADEXECPS2     6

/* The arguments OSDSYS was started with. */
#if ROMVER == 100
#define OSD_ARGC            (*(int *)0x28d280)
#define OSD_ARGV            ((char **)0x28d284)
#else
#define OSD_ARGC            (*(int *)0x28d800)
#define OSD_ARGV            ((char **)0x28d804)
#endif

static char *loadexec_args[LOADEXEC_MAXARGS];

void osd_loadexec(char *filename, int argc, char *argv[])
{
	register int sysno __asm__("$3");
	register char *arg_file __asm__("$4");
	register int arg_argc __asm__("$5");
	register char **arg_argv __asm__("$6");
	int i, n, count;

	for (i = 0, n = 0; i < argc; i++, n++) {
		loadexec_args[n] = argv[i];
	}
	count = OSD_ARGC;
	for (i = 1, n = argc; i < count && n < LOADEXEC_MAXARGS; i++, n++) {
		loadexec_args[n] = OSD_ARGV[i];
	}

	/* The system call itself: by now OSDSYS has taken the memory of EELOAD's stubs. */
	__asm__ volatile("li %0, %1" : "=r"(sysno) : "i"(SYS_LOADEXECPS2));
	__asm__ volatile("move %0, %1" : "=r"(arg_file) : "r"(filename));
	__asm__ volatile("move %0, %1" : "=r"(arg_argc) : "r"(n));
	__asm__ volatile("move %0, %1" : "=r"(arg_argv) : "r"(loadexec_args));
	__asm__ volatile("syscall" : : "r"(sysno), "r"(arg_file), "r"(arg_argc), "r"(arg_argv));
}
