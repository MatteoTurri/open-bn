/*
 * kpatch: started by the loader with the ROM kernel running, it patches the
 * kernel of the first consoles, resets the IOP, has a module there decrypt the
 * program of the MBR and starts that program.
 */

#include <stddef.h>
#include <eekernel.h>
#include <sifrpc.h>
#include <sifdev.h>
#include <bootinfo.h>
#include <cp0.h>
#include "../mbrserv/mbrserv.h"
#include "eeload.h"
#include "images.h"
#include "loadfile.h"
#include "libkernl/libkernl_internal.h"

#define BOOT_INFO       ((struct boot_info *)BOOT_INFO_ADDR)

/* The program of the MBR: romboot leaves it encrypted at the address it runs at. */
#define PROG_ADDR       0x100000
#define PROG_SIZE_MAX   0x80000

#define ARG_MAX         32
#define ARG_BUF_SIZE    1024
#define HEX_LEN         8

/* Leaves no trace of the last multiplication to the program started. */
#define CLEAR_HI_LO()   __asm__ volatile("pmthi $0; pmtlo $0")

/* the busy wait between the tries to bind the server of the module */
#define BIND_DELAY      10000

static char arg_buf[ARG_BUF_SIZE] __attribute__((aligned(CACHE_LINE_SIZE)));
static char *exec_argv[16];
static char *arg_ptrs[ARG_MAX];
static char arg_count_hex[HEX_LEN + 1];
static char arg_ptrs_hex[HEX_LEN + 1];
static MbrRequest mbr_request __attribute__((aligned(CACHE_LINE_SIZE)));
static sceSifClientData mbr_client;

static int load_module(void *image, int size);
static void put_hex(char *s, u_int value);

int main(int argc, char *argv[])
{
	struct boot_info *info = BOOT_INFO;
	char **args;
	u_char *romver;
	char *p;
	char c;
	int count;
	int i, j;

	/* the arguments of the program: the number of its own, and the address of their table */
	count = info->argc;
	args = info->argv;
	exec_argv[0] = "rom0:MBRBOOT";
	exec_argv[1] = arg_count_hex;
	exec_argv[2] = arg_ptrs_hex;
	p = arg_buf;
	put_hex(arg_count_hex, count);
	put_hex(arg_ptrs_hex, (u_int)arg_ptrs);
	for (i = 0; i < count; i++) {
		arg_ptrs[i] = p; /* NOTE: bug: no limit, bn passes up to 10 strings of 256 characters */
		j = 0;
		do {
			c = args[i][j++];
			*p++ = c;
		} while (c != '\0');
	}

	/* ROM 1.00 or 1.01 of a Japanese console */
	romver = info->romver;
	if (romver[0] == '0' && romver[1] == '1' && romver[2] == '0' && romver[4] == 'J') {
		if (romver[3] == '0') {
			install_eeload100();
		} else {
			install_eeload101();
		}
	}
	InitTLB();

	sceSifInitRpc(0);
	sceSifExitRpc();
	sceSifResetIop("", 0);
	while (!sceSifSyncIop())
		;
	lf_bind();
	load_module(iopmod, iopmod_end - iopmod); /* NOTE: bug: not checked: without the module the loop never ends */
	while (1) {
		sceSifBindRpc(&mbr_client, MBRSERV_ID, 0);
		if (mbr_client.serve != NULL) {
			break;
		}
		for (i = 0; i < BIND_DELAY; i++)
			;
	}
	mbr_request.dest = PROG_ADDR;
	mbr_request.src = (void *)PROG_ADDR;
	mbr_request.size = PROG_SIZE_MAX;
	FlushCache(WRITEBACK_DCACHE);
	/* NOTE: bug: the result is not checked: a program refused leaves only cleared memory to run */
	sceSifCallRpc(&mbr_client, MBRSERV_DECRYPT, 0, &mbr_request, sizeof(mbr_request), &mbr_request,
	    sizeof(mbr_request), NULL, NULL);

	CLEAR_HI_LO();
	_ExecPS2((void *)PROG_ADDR, 0, 3, exec_argv);
	return 0;
}

/* Loads a module from EE memory and starts it. */
static int load_module(void *image, int size)
{
	sceSifDmaData dma;
	void *addr;

	sceSifInitIopHeap();
	addr = sceSifAllocIopHeap(size);
	if (addr == NULL) {
		return -1;
	}
	dma.data = (u_int)image;
	dma.addr = (u_int)addr;
	dma.size = size;
	dma.mode = 0;
	FlushCache(WRITEBACK_DCACHE);
	sceSifSetDma(&dma, 1);
	iop_patch();
	lf_module_load("rom0:SYSCLIB", 0, NULL, 0);
	lf_buffer_load(addr, 0, NULL, 0);
	sceSifFreeSysMemory(addr);
	return 0;
}

/* Writes a value as eight hexadecimal digits. */
static void put_hex(char *s, u_int value)
{
	static const char hex_digits[] = "0123456789ABCDEF";
	int i;

	for (i = 0; i < HEX_LEN; i++) {
		s[i] = hex_digits[(value >> (28 - i * 4)) & 0xf];
	}
	s[HEX_LEN] = '\0';
}
