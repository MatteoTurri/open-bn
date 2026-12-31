/*
 * EELOAD, the program loader the kernel starts for LoadExecPS2: runs the
 * OSD of the ROM, or loads the IOP modules and the program its arguments name.
 * This build replaces the EELOAD of the first ROMs: the OSD it loads is
 * patched to pass its arguments on, and in ROM 1.00 to look for its update
 * under the name the later ones have.
 */

#include <eekernel.h>
#include <eeregs.h>
#include <sifdev.h>
#include <kmode.h>
#include <sbus.h>
#include "osdpatch.h"

#define NELEMS(a)       (sizeof(a) / sizeof((a)[0]))

#define OSDSYS_PATH     "rom0:OSDSYS"

/*
 * What patch_osdsys() changes in OSDSYS: its call of LoadExecPS2 and, in ROM 1.00, the text of an error and the strings
 * on its update.
 */
#if ROMVER == 100
#define OSD_LOADEXEC_CALL   0x204ad0
#define OSD_DVD_ERROR       ((char *)0x28b9b0)
#define OSD_UPDATE_PATH     ((char *)0x28b770)
#define OSD_UPDATE_ARGS     ((char *)0x28b790)
#define OSD_UPDATE_NAME     ((char *)0x28b8a0)
#else
#define OSD_LOADEXEC_CALL   0x204b28
#endif

/* Makes the call at addr one of the LoadExecPS2 of osdpatch.c. */
#define OPCODE_MASK     0xfc000000
#define PATCH_JAL(addr) \
	(*(u_int *)(addr) = (*(u_int *)(addr) & OPCODE_MASK) | (LOADEXEC_ADDR >> 2))

#define SBUS_WAIT       0x1000  /* turns of an empty loop */

/* What to run when no program is named. */
static char *default_programs[] = { OSDSYS_PATH };

/* The program loaded, ready to run. */
static sceExecData program = { 0 };

static void copy_string(char *dst, const char *src)
{
	while ((*dst++ = *src++))
		;
}

/* Patches the OSDSYS just loaded: the call of LoadExecPS2 and, in ROM 1.00, the name of the update. */
static void patch_osdsys(void)
{
	u_int *src, *dst, *end;

	FlushCache(WRITEBACK_DCACHE);
#if ROMVER == 100
	/* "The DVD player could not be started." */
	copy_string(OSD_DVD_ERROR,
	    "DVD\203v\203\214\201[\203\204\201[\202\252\213N\223\256"
	    "\202\305\202\253\202\334\202\271\202\361\202\305\202\265\202\275\201B");
	copy_string(OSD_UPDATE_PATH, "/BIEXEC-SYSTEM/osd110.elf");
	copy_string(OSD_UPDATE_ARGS, "-x mc%d:/BIEXEC-SYSTEM/osd110.elf");
	copy_string(OSD_UPDATE_NAME, "osd110.elf");
#endif
	PATCH_JAL(OSD_LOADEXEC_CALL);
	dst = (u_int *)LOADEXEC_ADDR;
	src = osdpatch_image;
	end = dst + ((u_int)osdpatch_image_end - (u_int)osdpatch_image) / sizeof(u_int);
	while (dst < end) {
		*dst++ = *src++;
	}
	FlushCache(WRITEBACK_DCACHE);
	FlushCache(INVALIDATE_ICACHE);
}

/* Restarts the DMA from the IOP if a packet has arrived, and lets the bus settle. */
static void drain_sif0(void)
{
	int i;

	if (*D_STAT & D_STAT_CIS5_M) {
		*D_STAT = D_STAT_CIS5_M;
		sceSifSetDChain();
		while (*SBUS_CTRL & SBUS_CTRL_BUSY_M)
			;
		i = SBUS_WAIT;
		while (i--)
			;
	}
}

static void wait_iop_boot(void)
{
	while (!(*SBUS_SMFLG & SBUS_SMFLG_BOOTEND))
		;
	*SBUS_SMFLG = SBUS_SMFLG_BOOTEND;
}

static void reset_iop(void)
{
	sceSifResetIop("", 0);
	while (!sceSifIsAliveIop())
		;
	wait_iop_boot();
}

/* Drops the transfer from the IOP the reset left pending: its flag can only be cleared in kernel mode. */
static void clear_sif0(void)
{
	u_int status;

	if (*SBUS_CTRL & SBUS_CTRL_SIF0_M) {
		ENTER_KERNEL_MODE(status);
		*IOP_SBUS_CTRL = SBUS_CTRL_SIF0_M;
		__asm__ volatile("sync");
		LEAVE_KERNEL_MODE(status);
		__asm__ volatile("ei");
	}
	if (*D_STAT & D_STAT_CIS5_M) {
		*D_STAT = D_STAT_CIS5_M;
	}
}

/* Returns what follows the prefix in the string, or 0 if it does not start with it. */
static char *skip_prefix(const char *prefix, char *str)
{
	while (*prefix) {
		if (*prefix++ != *str++) {
			return 0;
		}
	}
	return str;
}

static void run_program(int argc, char *argv[])
{
	FlushCache(WRITEBACK_DCACHE);
	sceSifExitCmd();
	ExecPS2((void *)program.epc, (void *)program.gp, argc, argv);
}

/* Starts the OSD, which reports that the program could not be loaded. */
static void boot_error(char *path)
{
	char *args[2];

	sceSifExitCmd();
	args[0] = "BootError";
	args[1] = path;
	ExecOSD(2, args);
}

/*
 * With arguments, resets the IOP and runs the program argv[1]. If that is
 * "moduleload" the options after it come first: "-m " and "-k " load an IOP
 * module, plain or encrypted, "-x " runs an encrypted program with the
 * arguments left. The path is in the same argument as its option.
 */
int main(int argc, char *argv[])
{
	char *path;
	int i;

	if (argc > 1) {
		argc--;
		argv++;
		drain_sif0();
		reset_iop();
		clear_sif0();
		sceSifInitRpc(0);
		if (skip_prefix("moduleload", argv[0])) {
			for (argc--, argv++; argc != 0; argc--, argv++) {
				if ((path = skip_prefix("-m ", argv[0]))) {
					sceSifLoadModule(path, 0, 0);
				} else if ((path = skip_prefix("-k ", argv[0]))) {
					sceSifLoadModuleEncrypted(path, 0, 0);
				} else if ((path = skip_prefix("-x ", argv[0]))) {
					FlushCache(WRITEBACK_DCACHE);
					if (sceSifLoadElfEncrypted(path, &program) < 0) {
						boot_error(path);
					}
					argv[0] = path;
					run_program(argc, argv);
				} else {
					break;
				}
			}
		}
		FlushCache(WRITEBACK_DCACHE);
		/* NOTE: bug: if only modules follow "moduleload", argv[0] is past the last argument */
		if (sceSifLoadElf(argv[0], &program) < 0) {
			boot_error(argv[0]);
		}
		if (skip_prefix(OSDSYS_PATH, argv[0])) {
			patch_osdsys();
		}
		run_program(argc, argv);
	}

	wait_iop_boot();
	sceSifInitRpc(0);
	FlushCache(WRITEBACK_DCACHE);
	for (i = 0; i < NELEMS(default_programs); i++) {
		if (sceSifLoadElf(default_programs[i], &program) >= 0) {
			break;
		}
	}
	patch_osdsys();
	/* NOTE: bug: if nothing was loaded, i is past the table and the entry is 0 */
	run_program(1, &default_programs[i]);
	return 0;
}
