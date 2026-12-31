/*
 * libkernl 2430: the code InitExecPS2 copies into the first kernels: an ExecPS2 that ends
 * the threads and resets the hardware first, and the calls on the settings of the OSD with
 * the fields those kernels lack, which InitExecPS2 does not install. The functions and the
 * variables of the kernel are used by their addresses.
 */

#include <stddef.h>
#include <eekernel.h>
#include <eeregs.h>
#include "../libkernl_internal.h"

/* The memory of the IOP, where it leaves the address of the settings it read from the NVRAM. */
#define IOP_RAM         0xbc000000
#define IOP_CONFIG_PTR  (*(u_char **)(IOP_RAM + 0x3c0))
#define CONFIG_OFFSET   15              /* of the settings from that address */

#define CONFIG2_SIZE    128

#define VBLANK_MASK     (1 << INTC_VBLANK_S)

/* kInitializeINTC(): all the causes but SBUS and SFIFO */
#define INTC_RESET_M    (0xffff & ~(1 << INTC_SBUS) & ~(1 << INTC_SFIFO))

/* kResetEE(): DMAC, VU1, VIF1, GIF, VU0, VIF0 and IPU */
#define EE_RESET_M      0x7f

#define THS_DORMANT     0x10            /* the status of a thread not started, or ended */

/* the thread control block of the kernel */
struct tcb {
	struct tcb *prev;
	struct tcb *next;
	int status;
	void *pc;
	void *sp;
	void *gp;
	short curr_priority;
	short init_priority;
	int wait_type;
	int sema_id;
	int wakeup_count;
	u_int attr;
	u_int option;
	void *entry;
	int argc;
	char *arg_string;
	void *stack;
	int stack_size;
	void *root;
	void *heap_end;
};

/* the settings of kGetOsdConfigParam() */
typedef struct {
	u_int spdifMode : 1;
	u_int screenType : 2;
	u_int videoOutput : 1;
	u_int japLanguage : 1;
	u_int ps1drvConfig : 8;
	u_int version : 3;
	u_int rest : 16;                /* language and time zone */
} config_param;

/*
 * the settings in the NVRAM: the version of them all (0: an early console, which has
 * no extended ones), and in the extended ones the summer time, the notation of the
 * date and the version
 */
#define NVRAM_CONFIG_SIZE       38
#define NVRAM_VERSION(c)        ((int)((c) >> 6) & 7)
#define NVRAM_VERSION2(c)       ((int)((c) >> 44) & 0xf)
#define NVRAM_SUMMERTIME_MASK   (1L << 40)
#define NVRAM_DATENOTATION_MASK (3L << 42)
#define NVRAM_VERSION2_MASK     (0xfL << 44)

void *GetEntryAddress(u_int num);
void kGetOsdConfigParam(config_param *config);
void kSetOsdConfigParam(config_param *config);
int kGetOsdConfigParam2(u_char *config, u_int size, u_int offset);
void kSetOsdConfigParam2(u_char *config, u_int size, u_int offset);
void *kExecPS2(void *entry, void *gp, int argc, char **argv);
static void InitConfig(u_long *config, int size);

static u_long nvram[(NVRAM_CONFIG_SIZE + 7) / 8] = { 1 << 6 }; /* version 1 */

/* the kernel's variables and functions */
static int *ThreadId = (int *)0x800125ec;
static int *ThreadStatus = (int *)0x800125f4; /* of the current thread */
static int (*kCancelWakeupThread)(int tid) = (int (*)(int))0x80004970;
static int (*kChangeThreadPriority)(int tid, int prio) = (int (*)(int, int))0x80004288;
static int (*kInitializePgifHandler)(void) = (int (*)(void))0x800021b0;
static int (*kInitializeSemaphores)(void) = (int (*)(void))0x80004e68;
static int (*kDeleteThread)(int tid) = (int (*)(int))0x80003f00;
static int (*kTerminateThread)(int tid) = (int (*)(int))0x80003e00;
static struct tcb *Threads = (struct tcb *)0x80017400;
static void (*kInitializeINTC)(int mask) = (void (*)(int))0x8000b8d0;
static void (*kInitializeTimers)(void) = (void (*)(void))0x8000b900;
static void (*kInitializeFPU)(void) = (void (*)(void))0x8000b7a8;
static void (*kInitializeScratchPad)(void) = (void (*)(void))0x8000b840;
static void (*kResetEE)(int mask) = (void (*)(int))0x8000ad68;
static void (*kInitializeGS)(void) = (void (*)(void))0x8000aa60;
static void (*kSetGsCrt)(int interlace, int omode, int ffmode) = (void (*)(int, int, int))0x8000a060;
static void (*kFlushDCache)(void) = (void (*)(void))0x80002a80;
static void (*kInvalidateICache)(void) = (void (*)(void))0x80002ac0;
static char *(*kCopyArg)(char *dst, char *src) = (char *(*)(char *, char *))0x80005560;
static int *ArgCount = (int *)0x80012600; /* unused, but part of the layout */
static char *ArgStrings = (char *)0x80012608;

static struct syscall_ent Entries[] = {
	{ OSD_SETCONFIG, kSetOsdConfigParam },
	{ OSD_GETCONFIG, kGetOsdConfigParam },
	{ OSD_SETCONFIG2, kSetOsdConfigParam2 },
	{ OSD_GETCONFIG2, kGetOsdConfigParam2 },
	{ EXECPS2_CALL, kExecPS2 },
};

static config_param Config;
static u_char Config2[CONFIG2_SIZE];

/*
 * Returns the function of an entry of the table of the system calls, or for EXECPS2_CALL the instruction
 * that calls it.
 */
void *GetEntryAddress(u_int num)
{
	u_int i;

	InitConfig(nvram, NVRAM_CONFIG_SIZE);
	for (i = 0; i < sizeof(Entries) / sizeof(Entries[0]); i++) {
		if (num == Entries[i].num) {
			if (num == EXECPS2_CALL) {
				return (void *)JAL((u_int)Entries[i].func);
			}
			return Entries[i].func;
		}
	}
	return NULL;
}

void kGetOsdConfigParam(config_param *config)
{
	config->spdifMode = Config.spdifMode;
	config->screenType = Config.screenType;
	config->videoOutput = Config.videoOutput;
	config->japLanguage = Config.japLanguage;
	config->ps1drvConfig = Config.ps1drvConfig;
	config->version = Config.version;
	config->rest = Config.rest;
}

void kSetOsdConfigParam(config_param *config)
{
	Config.spdifMode = config->spdifMode;
	Config.screenType = config->screenType;
	Config.videoOutput = config->videoOutput;
	Config.japLanguage = config->japLanguage;
	Config.ps1drvConfig = config->ps1drvConfig;
	Config.version = config->version;
	Config.rest = config->rest;
}

/* Copies the settings from the memory of the IOP to nvram; the arguments are not used. */
static void InitConfig(u_long *config, int size)
{
	u_char *src, *dst;
	int i;

	src = IOP_CONFIG_PTR;
	if (src != NULL) {
		src += IOP_RAM;
		src += CONFIG_OFFSET;
		dst = (u_char *)nvram;
		for (i = 0; i < NVRAM_CONFIG_SIZE; i++) {
			dst[i] = src[i];
		}
	}
	/* An early console has no extended settings. */
	if (NVRAM_VERSION(nvram[0]) == 0) {
		nvram[0] &= ~NVRAM_SUMMERTIME_MASK;
		nvram[0] &= ~NVRAM_DATENOTATION_MASK;
		nvram[0] &= ~NVRAM_VERSION2_MASK;
	}
}

/* Returns the version of the extended settings, 0 on an early console. */
int kGetOsdConfigParam2(u_char *config, u_int size, u_int offset)
{
	u_int i;
	u_int j;

	if (size + offset > CONFIG2_SIZE) {
		if (offset < CONFIG2_SIZE) {
			size = CONFIG2_SIZE - offset;
		} else {
			offset = CONFIG2_SIZE;
			size = 0;
		}
	}
	for (i = offset, j = 0; i < size + offset; i++, j++) {
		config[j] = Config2[i];
	}
	if (NVRAM_VERSION(nvram[0]) == 0) {
		return 0;
	}
	return NVRAM_VERSION2(nvram[0]);
}

void kSetOsdConfigParam2(u_char *config, u_int size, u_int offset)
{
	u_int i;
	u_int j;

	if (size + offset > CONFIG2_SIZE) {
		if (offset < CONFIG2_SIZE) {
			size = CONFIG2_SIZE - offset;
		} else {
			offset = CONFIG2_SIZE;
			size = 0;
		}
	}
	for (i = offset, j = 0; i < size + offset; i++, j++) {
		Config2[i] = config[j];
	}
}

/* Resets the GS at the start of a vertical blank, then the rest of the hardware. */
static void ResetHardware(void)
{
	*INTC_STAT = VBLANK_MASK;
	while (!(*INTC_STAT & VBLANK_MASK))
		;
	*INTC_STAT = VBLANK_MASK;
	kInitializeGS();
	kSetGsCrt(1, 2, 1); /* interlaced, NTSC, frame mode */
	kInitializeINTC(INTC_RESET_M);
	kInitializeTimers();
	kResetEE(EE_RESET_M);
	kInitializeFPU();
	kInitializeScratchPad();
}

/* Makes the current thread the main one of the program at entry. */
void *kExecPS2(void *entry, void *gp, int argc, char **argv)
{
	char *p;
	int tid;
	int i;

	tid = *ThreadId;
	kCancelWakeupThread(tid);
	kChangeThreadPriority(tid, 0);
	/* Thread 0 is the idle thread of the kernel. */
	for (i = 1; i < MAX_THREADS; i++) {
		if (Threads[i].status != 0 && i != tid) {
			if (Threads[i].status == THS_DORMANT) {
				kDeleteThread(i);
			} else {
				kTerminateThread(i);
				kDeleteThread(i);
			}
		}
	}
	kInitializeSemaphores();
	kInitializePgifHandler();
	*ThreadStatus = 0;
	ResetHardware();

	p = ArgStrings;
	for (i = 0; i < argc; i++) {
		p = kCopyArg(p, argv[i]);
	}
	Threads[tid].arg_string = ArgStrings;
	Threads[tid].pc = entry;
	Threads[tid].entry = entry;
	Threads[tid].gp = gp;
	Threads[tid].argc = argc;
	Threads[tid].curr_priority = 0;
	Threads[tid].wakeup_count = 0;
	Threads[tid].wait_type = 0;
	Threads[tid].sema_id = 0;
	Threads[tid].init_priority = 0;
	kInvalidateICache();
	kFlushDCache();
	return entry;
}
