/*
 * romboot: puts the console back in the state the ROM leaves it in. It copies the kernel of the ROM to RAM, patched so
 * that it only sets itself up and starts the loader, resets the IOP through the SBIOS of Linux, clears the processor
 * and jumps to the kernel.
 */

#include <stddef.h>
#include <string.h>
#include <eekernel.h>
#include <eeregs.h>
#include <sifcmd.h>
#include <bootinfo.h>
#include <cpureset.h>
#include <kseg.h>
#include <sbios.h>
#include <sbus.h>
#include "dev9.h"
#include "loader.h"
#include "romdir.h"

/* an instruction replaced in the kernel */
struct patch {
	u_int *addr;
	u_int insn;             /* the original one */
};

/* Physical addresses. Each piece waits above, out of the way of the kernel, until Linux is no longer needed. */
#define LOADER_WORK     0xe00000
#define PROGRAM_WORK    0xe40000
#define KERNEL_WORK     0xf00000
#define WORK_END        0x1000000
#define PROGRAM_SRC     0x1040000       /* the program read from the disk, where stage 1 puts it */

#define KERNEL_ADDR     0
#define KERNEL_ENTRY    0x1000
#define PROGRAM_ADDR    0x100000

#define BOOT_INFO       ((struct boot_info *)KSEG1(BOOT_INFO_ADDR))

#define ROM_START       0x1fc00000
#define ROM_SCAN_END    0x1fc10000      /* ROMDIR is in the first 64 KB */

#define SPRAM_ADDR      0x70000000
#define SPRAM_MEMSIZE   ((u_int *)0x70003ff0)   /* the size of the RAM, for the kernel */

#define TLB_UNUSED_TOP  0x7fffe000      /* the addresses of the unused entries go down from here */

/* every interrupt of INTC but those of the SBUS and of the SFIFO */
#define INTC_RESET_M    (0xffff & ~(1 << INTC_SBUS | 1 << INTC_SFIFO))

#define PATCH_SCAN_LEN  256             /* the instructions looked at from the entry of the kernel */
#define PATCH_MAX       64

/* MIPS instructions */
#define INSN_OP(insn)   ((insn) & 0xfc000000)
#define OP_J            0x08000000
#define OP_JAL          0x0c000000
#define INSN_NOP        0
#define INSN_BREAK      0x0000000d
#define INSN_J(func)    (OP_J | (((u_int)(func) & 0x0ffffffc) >> 2))

static sceSifCmdResetData reset_packet __attribute__((aligned(64)));
static struct romdir romdir;
static struct romfile file;
static sbios_t sbios;
static struct patch patches[PATCH_MAX];
static char romver[16];         /* the file ROMVER of the ROM */
static int program_argc;
static char **program_argv;

static void leave_kernel(void);
static struct romdir *romdir_open(u_int start, u_int end, struct romdir *dir);
static struct romfile *romdir_find(struct romdir *dir, const char *name, struct romfile *file);

/* Pulses a register of the DEV9 controller, a different one for each type; perhaps it turns the device off. */
static inline void dev9_pulse(void)
{
	if ((KSEG1_REG(DEV9_REV) & DEV9_REV_TYPE_M) == DEV9_TYPE_PCMCIA) {
		KSEG1_REG(DEV9_PCMCIA_147E) = 1;
		KSEG1_REG(DEV9_PCMCIA_147E) = 0;
	} else if ((KSEG1_REG(DEV9_REV) & DEV9_REV_TYPE_M) == DEV9_TYPE_EXPBAY) {
		KSEG1_REG(DEV9_EXPBAY_1466) = 1;
		KSEG1_REG(DEV9_EXPBAY_1466) = 0;
	}
}

/*
 * Patches the start of the copy of the kernel at p: removes the third call and the first break, and turns each jump
 * into one to leave_kernel(). Keeps the original instructions in patches[], with their final addresses.
 */
static inline void patch_kernel(u_int *p)
{
	int j, n;
	int njal, nbreak;
	u_int insn;

	memset(patches, 0, sizeof(patches));
	n = 0;
	njal = 0;
	nbreak = 0;
	for (j = 0; j < PATCH_SCAN_LEN; j++) {
		insn = *p;
		patches[n].addr = (u_int *)KSEG0(KERNEL_ENTRY) + j;
		patches[n].insn = insn;
		if (INSN_OP(insn) == OP_JAL && njal < 3) {
			if (njal == 2) {
				*p = INSN_NOP;
				n++;
			}
			njal++;
		} else if (insn == INSN_BREAK && nbreak == 0) {
			*p = INSN_NOP;
			nbreak = 1;
			n++;
		} else if (INSN_OP(insn) == OP_J) {
			*p = INSN_J(leave_kernel);
			n++;
		}
		p++;
	}
	patches[n].addr = NULL;
}

/* Clears the TLB, maps the scratchpad with the first entry and gives the others unused addresses, not valid. */
static inline void tlb_init(void)
{
	u_int i;
	u_int vaddr;

	for (i = 0; i < TLB_ENTRIES; i++) {
		TLB_WRITE(i, 0, 0, 0, 0);
	}
	i = 0;
	TLB_WRITE(i, 0, SPRAM_ADDR, ENTRYLO_SPRAM | ENTRYLO_D | ENTRYLO_V | ENTRYLO_G,
	    ENTRYLO_D | ENTRYLO_V | ENTRYLO_G);
	vaddr = TLB_UNUSED_TOP;
	for (i = 1; i < TLB_ENTRIES; i++) {
		TLB_WRITE(i, 0, ENTRYHI_VPN2(vaddr), ENTRYLO_UNCACHED | ENTRYLO_D | ENTRYLO_G,
		    ENTRYLO_UNCACHED | ENTRYLO_D | ENTRYLO_G);
		vaddr -= TLB_PAIR_SIZE;
	}
}

/*
 * Starts the ROM kernel, and through it the loader, kpatch and the program at PROGRAM_SRC, with argc and argv as its
 * arguments. sbios_var is the variable of the Linux kernel with the entry of the SBIOS.
 */
void boot_rom_kernel(sbios_t *sbios_var, u_int memsize, u_int program_size, int argc, char **argv)
{
	struct sb_sifsendcmd_arg arg;
	u_int kernel_size;
	u_int loader_size;
	u_int status;
	u_int *dst, *src;
	u_int i;

	STATUS_IE_ON();
	sbios = *sbios_var;
	program_argc = argc;
	program_argv = argv;
	memset((void *)KSEG1(LOADER_WORK), 0, PROGRAM_WORK - LOADER_WORK);
	memset((void *)KSEG1(PROGRAM_WORK), 0, KERNEL_WORK - PROGRAM_WORK);
	memset((void *)KSEG1(KERNEL_WORK), 0, WORK_END - KERNEL_WORK);
	loader_size = loader_end - loader;
	memcpy((void *)KSEG1(LOADER_WORK), loader, loader_size);
	memcpy((void *)KSEG1(PROGRAM_WORK), (void *)KSEG0(PROGRAM_SRC), program_size);
	if (romdir_open(KSEG1(ROM_START), KSEG1(ROM_SCAN_END), &romdir) == NULL) {
		for (;;)
			;
	}
	if (romdir_find(&romdir, "KERNEL", &file) == NULL) {
		for (;;)
			;
	}
	kernel_size = file.entry->size;
	dst = (u_int *)KSEG1(KERNEL_WORK);
	src = (u_int *)file.data;
	for (i = 0; i < kernel_size; i += 4) {
		*dst++ = *src++;
	}
	if (romdir_find(&romdir, "ROMVER", &file) == NULL) {
		for (;;)
			;
	}
	memcpy(romver, file.data, file.entry->size);

	patch_kernel((u_int *)KSEG1(KERNEL_WORK + KERNEL_ENTRY));

	KSEG1_REG(SPD_INTR_MASK) = 0;
	dev9_pulse();
	KSEG1_REG(SBUS_F2A0) = KSEG1_REG(SBUS_F2A0);
	sbios(SB_GETVER, NULL); /* redundant as written */

	reset_packet.chdr.daddr = 0;
	reset_packet.chdr.dsize = 0;
	reset_packet.chdr.psize = sizeof(reset_packet);
	reset_packet.arg[0] = '\0';
	reset_packet.flag = 0;
	reset_packet.size = 0;
	reset_packet.chdr.fcode = SIF_CMDC_RESET_CMD;
	arg.cid = SIF_CMDC_RESET_CMD;
	arg.packet = &reset_packet;
	arg.packet_size = sizeof(reset_packet);
	arg.src = NULL;
	arg.dest = NULL;
	arg.size = 0;
	sbios(SB_SIFSENDCMD, &arg);
	KSEG1_REG(SBUS_SMFLG) = KSEG1_REG(SBUS_SMFLG);

	do {
		DI_READ_STATUS(status);
	} while (status & STATUS_EIE);
	STATUS_INTR_CLEAR();
	KSEG1_REG(D_STAT) = KSEG1_REG(D_STAT);
	KSEG1_REG(INTC_MASK) = KSEG1_REG(INTC_MASK) & INTC_RESET_M;
	KSEG1_REG(INTC_STAT) = KSEG1_REG(INTC_STAT);
	__asm__ volatile("sync");

	tlb_init();
	*SPRAM_MEMSIZE = memsize;
	DCACHE_WBINV_ALL();

	memset((void *)KSEG1(KERNEL_ADDR), 0, PROGRAM_ADDR - KERNEL_ADDR);
	memcpy((void *)KSEG1(KERNEL_ADDR), (void *)KSEG1(KERNEL_WORK), kernel_size);
	memcpy((void *)KSEG1(LOADER_ADDR), (void *)KSEG1(LOADER_WORK), loader_size);
	memcpy((void *)KSEG1(PROGRAM_ADDR), (void *)KSEG1(PROGRAM_WORK), program_size);
	BOOT_INFO->romver = (u_char *)PHYS_ADDR(romver);
	BOOT_INFO->argc = program_argc;
	BOOT_INFO->argv = (char **)PHYS_ADDR(program_argv);
	RUN_UNCACHED();
	ICACHE_INV_ALL();
	CP0_CLEAR();
	FPU_CLEAR();
	JUMP_CLEARED(KSEG0(KERNEL_ENTRY));
}

/*
 * Where the patched kernel jumps when it has set itself up: puts the original instructions back and returns from the
 * exception into the loader.
 */
static void leave_kernel(void)
{
	int i;

	for (i = 0; patches[i].addr != NULL; i++) {
		*patches[i].addr = patches[i].insn;
	}
	dev9_pulse();
	ERET_CLEARED(LOADER_ADDR);
}

/* Looks for the directory of the ROMDIR image at start; returns dir, or NULL when it is not before end. */
static struct romdir *romdir_open(u_int start, u_int end, struct romdir *dir)
{
	struct romdir_entry *e;
	u_int offset;

	for (e = (struct romdir_entry *)start, offset = 0; (u_int)e < end; e++, offset += sizeof(*e)) {
		if (ROMDIR_IS_RESET(e, offset)) {
			dir->image = (char *)start;
			dir->entries = e;
			dir->extinfo = (char *)e + e[1].size;   /* the second entry is that of ROMDIR */
			return dir;
		}
	}
	dir->image = NULL;
	return NULL;
}

/* Looks for a file of the image; returns file, or NULL when there is none with that name. */
static struct romfile *romdir_find(struct romdir *dir, const char *name, struct romfile *file)
{
	struct romdir_entry *e;
	u_int key[ROM_NAME_WORDS];
	u_int offset, extinfo;
	int i;

	key[0] = key[1] = key[2] = 0;
	offset = 0;
	extinfo = 0;
	i = 0;
	e = dir->entries;
	for (; i < (int)sizeof(key) && *name > ' '; i++) {
		((char *)key)[i] = *name++;
	}
	for (; ROMDIR_NAME_WORD(e, 0) != 0; e++) {
		if (ROMDIR_NAME_EQ(e, key)) {
			file->entry = e;
			file->data = dir->image + offset;
			file->extinfo = NULL;
			if (e->extinfo_size != 0) {
				file->extinfo = dir->extinfo + extinfo;
			}
			return file;
		}
		offset += ROMDIR_ALIGN(e->size);
		extinfo += e->extinfo_size;
	}
	return NULL;
}
