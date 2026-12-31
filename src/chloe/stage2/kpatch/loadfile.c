/*
 * The LOADFILE server of the ROM, taught to load a module from a buffer in IOP
 * memory through a stub sent to it, and the calls to it.
 */

#include <stddef.h>
#include <string.h>
#include <eekernel.h>
#include <sifcmd.h>
#include <sifrpc.h>
#include <sifdev.h>
#include <cp0.h>
#include "images.h"
#include "loadfile.h"
#include "libkernl/libkernl_internal.h"

#define LF_SERVER       0x80000006

#define LF_MOD_LOAD     0
#define LF_BUF_LOAD     6       /* the function that iop_patch() adds, the first free number */

#define LF_PATHMAX      252
#define LF_ARGMAX       252

#define QUADWORD_SIZE   16      /* the unit of a transfer to the IOP */

/* The reply overwrites the start of the request, one word for a path and two for a buffer. */
struct lf_module_load_arg {
	union {
		int arg_len;
		int result;
	} p;
	int unused_04; /* unused, but part of the layout */
	char path[LF_PATHMAX];
	char args[LF_ARGMAX];
};

struct lf_buffer_load_arg {
	union {
		void *addr;
		int result;
	} p;
	int arg_len;
	char unused_08[LF_PATHMAX]; /* unused, but part of the layout */
	char args[LF_ARGMAX];
};

static u_char iop_patch_buf[QUADWORD_SIZE] __attribute__((aligned(CACHE_LINE_SIZE)));
static sceSifClientData lf_client;
static union {
	struct lf_module_load_arg module;
	struct lf_buffer_load_arg buffer;
} lf_arg __attribute__((aligned(CACHE_LINE_SIZE)));
static char *iop_mem;                   /* copy of the start of the IOP memory */

static int iop_read(u_int addr, u_int *data);
static int iop_write(u_int addr, u_int data);

int lf_bind(void)
{
	int i;

	sceSifInitRpc(0);
	while (1) {
		if (sceSifBindRpc(&lf_client, LF_SERVER, 0) < 0) {
			return 1;
		}
		if (lf_client.serve != NULL) {
			break;
		}
		i = SIF_RETRY_DELAY;
		while (i--)
			;
	}
	return 0;
}

/* Frees the packet of a request that will get no reply. */
void lf_unbind(void)
{
	sceSifRpcPkt *pkt = lf_client.rpcd.paddr;

	pkt->rpc_id = 0;
	pkt->rec_id &= ~PACKET_F_ALLOC;
}

/* where iop_patch() copies the start of the IOP memory to, and how much */
#define IOP_MEM_COPY            ((char *)0x01e00000)
#define IOP_MEM_COPY_SIZE       0x80000

/* instructions of the IOP */
#define IMM_MASK        0xffff
#define LUI_S1(imm)     (0x3c110000 | (imm))
#define ORI_S1(imm)     (0x36310000 | (imm))
#define SLTIU_V0_A0(imm) (0x2c820000 | (imm))
#define LUI_V0(imm)     (0x3c020000 | (imm))
#define ADDIU_V0_V0(imm) (0x24420000 | (imm))
#define ADDIU_SP_SP(imm) (0x27bd0000 | ((imm) & IMM_MASK))
#define BNEZ_V0(off)    (0x14400000 | (off))
#define SW_RA_SP(off)   (0xafbf0000 | (off))
#define MOVE_V0_ZERO    0x00001021
#define SLL_V0_A0(sa)   (0x00041000 | (sa) << 6)
#define OPCODE_MASK     0xffff0000      /* of an instruction with an immediate */

/*
 * The list of the modules of the IOP, by address: each has a record before its text, whose first word is the address of
 * the next one. SYSMEM is the first and LOADCORE the second.
 */
#define IOP_MODULE_LIST 0x800
#define MODINFO_NAME    0x04
#define MODINFO_TEXT    0x18
#define MODINFO_TEXT_SIZE 0x1c

/* The export table of a library. Its first word is the address of the next library. */
#define EXPORT_VERSION  0x08
#define EXPORT_NAME     0x0c
#define EXPORT_FUNCS    0x14
#define LOADCORE_SCAN_SIZE 0x200
#define LOADCORE_LIBLIST 3      /* GetLoadcoreInternalData(), whose first word is the list of the libraries */
#define MODLOAD_START_MODULE 8
#define MODLOAD_LOAD_BUFFER 10

/*
 * Makes the dispatcher of the LOADFILE server accept one more function, which runs a copy of lbbyee_stub. Returns 1 if
 * it does not find what it changes.
 */
int iop_patch(void)
{
	sceSifReceiveData rd;
	sceSifDmaData dma;
	u_int load_buffer, start_module;
	u_int dispatch_check, dispatch_entry;
	void *stub;
	u_int *code;

	iop_mem = IOP_MEM_COPY;
	SyncDCache(IOP_MEM_COPY, IOP_MEM_COPY + IOP_MEM_COPY_SIZE);
	if (sceSifGetOtherData(&rd, 0, iop_mem, IOP_MEM_COPY_SIZE, 0) < 0) {
		return 1;
	}
	load_buffer = 0;
	start_module = 0;
	dispatch_check = 0;
	dispatch_entry = 0;
	iop_find_modload(&load_buffer, &start_module);
	iop_find_loadfile(&dispatch_check, &dispatch_entry);
	if (load_buffer == 0 || start_module == 0 || dispatch_check == 0 || dispatch_entry == 0) {
		return 1;
	}
	sceSifInitIopHeap();
	stub = sceSifAllocIopHeap(sizeof(lbbyee_stub));
	code = &lbbyee_stub[LBBYEE_LOAD_CALL];
	code[0] = JAL(load_buffer);
	code[LBBYEE_DATA_HI - LBBYEE_LOAD_CALL] = LUI_S1(((u_int)stub + LBBYEE_DATA) >> 16);
	code[LBBYEE_DATA_LO - LBBYEE_LOAD_CALL] = ORI_S1(((u_int)stub + LBBYEE_DATA) & IMM_MASK);
	code[LBBYEE_START_CALL - LBBYEE_LOAD_CALL] = JAL(start_module);
	/* The words written are all in the first line of the cache. */
	SyncDCache(lbbyee_stub, (char *)lbbyee_stub + CACHE_LINE_SIZE - 1);
	dma.data = (u_int)lbbyee_stub;
	dma.addr = (u_int)stub;
	dma.size = sizeof(lbbyee_stub);
	dma.mode = 0;
	DI();
	sceSifSetDma(&dma, 1);
	EI();
	iop_write(dispatch_entry, (u_int)stub);
	iop_write(dispatch_check, SLTIU_V0_A0(LF_BUF_LOAD + 1));
	return 0;
}

/* Finds two of modload's exports, through loadcore's list of libraries. */
void iop_find_modload(u_int *load_buffer, u_int *start_module)
{
	u_int loadcore, text, size;
	u_int lui, addiu;
	u_int lib;
	u_int fn;
	u_char *p;
	u_char *lp;
	int i;

	if (iop_read(IOP_MODULE_LIST, &loadcore) < 0) {
		return;
	}
	if (iop_read(loadcore + MODINFO_TEXT, &text) < 0) {
		return;
	}
	if (iop_read(loadcore + MODINFO_TEXT_SIZE, &size) < 0) {
		return;
	}
	/* the table of loadcore, at the end of its text: next library at 0x830, version 1.1 and name */
	p = (u_char *)iop_mem + (text + size) - LOADCORE_SCAN_SIZE;
	for (i = LOADCORE_SCAN_SIZE - EXPORT_FUNCS - (LOADCORE_LIBLIST + 1) * 4; i >= 0; i -= 4) {
		if (p[i] == 0x30 && p[i + 1] == 0x08 && p[i + 2] == 0 && p[i + 3] == 0 && p[i + EXPORT_VERSION] == 1
		    && p[i + EXPORT_VERSION + 1] == 1 && p[i + EXPORT_NAME] == 'l' && p[i + EXPORT_NAME + 1] == 'o'
		    && p[i + EXPORT_NAME + 2] == 'a' && p[i + EXPORT_NAME + 3] == 'd' && p[i + EXPORT_NAME + 4] == 'c'
		    && p[i + EXPORT_NAME + 5] == 'o' && p[i + EXPORT_NAME + 6] == 'r'
		    && p[i + EXPORT_NAME + 7] == 'e') {
			break;
		}
	}
	if (i < 0) {
		return;
	}
	/* The function loads the address of the data it returns in two instructions. */
	fn = *(u_int *)(p + i + EXPORT_FUNCS + LOADCORE_LIBLIST * 4);
	if (iop_read(fn, &lui) < 0) {
		return;
	}
	if ((lui & OPCODE_MASK) != LUI_V0(0)) {
		return;
	}
	if (iop_read(fn + 4, &addiu) < 0) {
		return;
	}
	if ((addiu & OPCODE_MASK) != ADDIU_V0_V0(0)) {
		return;
	}
	if (iop_read((lui << 16) + ((int)(addiu << 16) >> 16), &lib) < 0) {
		return;
	}
	while (lib != 0) {
		lp = (u_char *)iop_mem + lib;
		if (lp[EXPORT_NAME] == 'm' && lp[EXPORT_NAME + 1] == 'o' && lp[EXPORT_NAME + 2] == 'd'
		    && lp[EXPORT_NAME + 3] == 'l' && lp[EXPORT_NAME + 4] == 'o' && lp[EXPORT_NAME + 5] == 'a'
		    && lp[EXPORT_NAME + 6] == 'd' && lp[EXPORT_NAME + 7] == '\0') {
			if (load_buffer != NULL) {
				*load_buffer = *(u_int *)(lp + EXPORT_FUNCS + MODLOAD_LOAD_BUFFER * 4);
			}
			if (start_module != NULL) {
				*start_module = *(u_int *)(lp + EXPORT_FUNCS + MODLOAD_START_MODULE * 4);
			}
			return;
		}
		lib = *(u_int *)lp;
	}
}

/*
 * Finds in the dispatcher of the LOADFILE server the instruction that checks the function number, and in its jump table
 * the entry of LF_BUF_LOAD.
 */
void iop_find_loadfile(u_int *check, u_int *entry)
{
	u_int mod, name;
	u_int text, end;
	u_int *w;
	int i;

	mod = IOP_MODULE_LIST;
	while (mod != 0) {
		if (iop_read(mod + MODINFO_NAME, &name) < 0) {
			return;
		}
		if (name != 0 && strcmp(iop_mem + name, "LoadModuleByEE") == 0) {
			break;
		}
		if (iop_read(mod, &mod) < 0) {
			return;
		}
	}
	if (mod == 0) {
		return;
	}
	if (iop_read(mod + MODINFO_TEXT, &text) < 0) {
		return;
	}
	if (iop_read(mod + MODINFO_TEXT_SIZE, &end) < 0) {
		return;
	}
	end = text + end;
	for (i = 0; text + i + 0x18 < end; i += 4) {
		w = (u_int *)(iop_mem + text + i);
		/* the start of the dispatcher: the check, the return of 0 and the index in the table */
		if (w[0] == ADDIU_SP_SP(-24) && w[1] == SLTIU_V0_A0(LF_BUF_LOAD) && w[2] == BNEZ_V0(3)
		    && w[3] == SW_RA_SP(16) && w[5] == MOVE_V0_ZERO && w[6] == SLL_V0_A0(2)) {
			if (check != NULL) {
				*check = text + i + 4;
			}
			if (entry != NULL) {
				/*
				 * The address of the table (in end), from the two instructions that load it;
				 * text is its upper half.
				 */
				text = w[7] & IMM_MASK;
				end = (text << 16) + (short)w[9];
				*entry = end + LF_BUF_LOAD * 4;
			}
			return;
		}
	}
}

/* Reads a word of the copy; addr is not checked. Always returns 0. */
static int iop_read(u_int addr, u_int *data)
{
	*data = *(u_int *)(iop_mem + addr);
	return 0;
}

/* Writes a word in the memory of the IOP, with the rest of its quadword from the copy. Always returns 0. */
static int iop_write(u_int addr, u_int data)
{
	sceSifDmaData dma;
	u_int base;

	base = addr & ~(QUADWORD_SIZE - 1);
	memcpy(iop_patch_buf, iop_mem + base, sizeof(iop_patch_buf));
	*(u_int *)&iop_patch_buf[addr & (QUADWORD_SIZE - 1)] = data;
	SyncDCache(iop_patch_buf, iop_patch_buf + CACHE_LINE_SIZE - 1);
	dma.data = (u_int)iop_patch_buf;
	dma.addr = base;
	dma.size = sizeof(iop_patch_buf);
	dma.mode = 0;
	DI();
	sceSifSetDma(&dma, 1);
	EI();
	return 0;
}

int lf_module_load(const char *path, int arglen, const char *args, int mode)
{
	strncpy(lf_arg.module.path, path, LF_PATHMAX);
	lf_arg.module.path[LF_PATHMAX - 1] = '\0';
	if (args != NULL) {
		memcpy(lf_arg.module.args, args, arglen);
		lf_arg.module.p.arg_len = arglen;
	} else {
		lf_arg.module.args[0] = '\0';
		lf_arg.module.p.arg_len = 0;
	}
	if (sceSifCallRpc(&lf_client, LF_MOD_LOAD, mode, &lf_arg, sizeof(lf_arg.module), &lf_arg,
	        sizeof(lf_arg.module.p), NULL, NULL)
	    < 0) {
		return -SCE_ECALLMISS;
	}
	return lf_arg.module.p.result;
}

int lf_buffer_load(void *addr, int arglen, const char *args, int mode)
{
	lf_arg.buffer.p.addr = addr;
	if (args != NULL) {
		if (arglen > LF_ARGMAX) {
			memcpy(lf_arg.buffer.args, args, LF_ARGMAX);
			lf_arg.buffer.arg_len = LF_ARGMAX;
		} else {
			memcpy(lf_arg.buffer.args, args, arglen);
			lf_arg.buffer.arg_len = arglen;
		}
	} else {
		lf_arg.buffer.arg_len = 0;
	}
	if (sceSifCallRpc(&lf_client, LF_BUF_LOAD, mode, &lf_arg, sizeof(lf_arg.buffer), &lf_arg,
	        offsetof(struct lf_buffer_load_arg, unused_08), NULL, NULL)
	    < 0) {
		return -SCE_ECALLMISS;
	}
	return lf_arg.buffer.p.result;
}
