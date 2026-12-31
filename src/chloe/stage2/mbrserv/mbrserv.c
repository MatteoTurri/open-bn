/*
 * The server that decrypts a program for the EE: it gets the program from the EE's memory, clears
 * that memory, has secrman decrypt the program and puts it at its address. mbrstart.c starts this module.
 */

#include <kernel.h>
#include <secrman.h>
#include <sif.h>
#include <sifrpc.h>
#include <sysclib.h>
#include <sysmem.h>
#include "mbrserv.h"

#define SERVER_PRIO         50
#define SERVER_STACK_SIZE   0x12000 /* send_program() has a page on it */

/* The memory of the EE above the kernel. */
#define EE_USER_START       0x00100000
#define EE_USER_END         0x02000000

#define CLEAR_PAGE          0x10000
#define CLEAR_PAGES         32      /* pages cleared with one list of transfers */

/* The bytes checked in the header of the encrypted program, and their values in an MBR program. */
#define HEADER_KIND         0
#define HEADER_KIND_MBR     1
#define HEADER_FLAGS        3
#define HEADER_FLAG_MBR     0x04

static u_int request[32];
static sceSifQueueData queue;
static sceSifServeData server;

/*
 * Clears the EE's memory, decrypts the program and copies size bytes of it to dest there, then clears
 * the IOP's copy. Returns 0, or -1 if the program cannot be decrypted.
 */
static int send_program(u_int dest, u_char *program, int size)
{
	sceSifDmaData dma;
	sceSifDmaData clear[CLEAR_PAGES];
	u_char zeros[CLEAR_PAGE];
	void *contents;
	u_int addr;
	u_int id;
	int i;

	memset(zeros, 0, CLEAR_PAGE);
	addr = EE_USER_START;
	do {
		for (i = 0; i < CLEAR_PAGES; i++) {
			clear[i].addr = addr;
			clear[i].data = (u_int)zeros;
			clear[i].size = CLEAR_PAGE;
			clear[i].mode = 0;
			addr += CLEAR_PAGE;
		}
		do {
			int oldstat;

			CpuSuspendIntr(&oldstat);
			id = sceSifSetDma(clear, CLEAR_PAGES);
			CpuResumeIntr(oldstat);
		} while (id == 0);
	} while (addr < EE_USER_END); /* the last list goes 1 MB past the end */

	if (program[HEADER_KIND] != HEADER_KIND_MBR || !(program[HEADER_FLAGS] & HEADER_FLAG_MBR)) {
		return -1;
	}
	contents = SecrDiskBootFile(program);
	if (contents == NULL) {
		return -1;
	}
	dma.data = (u_int)contents;
	dma.addr = dest;
	dma.size = size; /* NOTE: bug: from contents on there is less, by the size of the header */
	dma.mode = 0;
	do {
		int oldstat;

		CpuSuspendIntr(&oldstat);
		id = sceSifSetDma(&dma, 1);
		CpuResumeIntr(oldstat);
	} while (id == 0);
	while (sceSifDmaStat(id) >= 0)
		;
	memset(program, 0, size);
	return 0;
}

static void server_thread(int thid);
static void *serve(u_int fno, void *buff, int size);

int start(int argc, char **argv)
{
	struct ThreadParam param;
	int thid;

	param.attr = TH_C;
	param.entry = server_thread;
	param.initPriority = SERVER_PRIO;
	param.stackSize = SERVER_STACK_SIZE;
	param.option = 0;
	thid = CreateThread(&param);
	if (thid < 0) {
		return NO_RESIDENT_END;
	}
	StartThread(thid, thid);
	return RESIDENT_END;
}

/* The thread of the server; thid is its own id. */
static void server_thread(int thid)
{
	sceSifInitRpc(0);
	sceSifSetRpcQueue(&queue, thid);
	sceSifRegisterRpc(&server, MBRSERV_ID, serve, request, NULL, NULL, &queue);
	sceSifRpcLoop(&queue);
}

/* Serves a request, whatever its number: gets the program from the EE and sends it back decrypted. */
static void *serve(u_int fno, void *buff, int size)
{
	MbrRequest *req = buff;
	sceSifReceiveData rd;
	void *program;
	int oldstat;
	int result;

	CpuSuspendIntr(&oldstat);
	program = AllocSysMemory(ALLOC_FIRST, req->size, NULL); /* NOTE: bug: not checked: the program would go to 0 */
	CpuResumeIntr(oldstat);
	result = sceSifGetOtherData(&rd, req->src, program, req->size, 0);
	if (result == 0) {
		result = send_program(req->dest, program, req->size);
	}
	req->result = result;
	CpuSuspendIntr(&oldstat);
	FreeSysMemory(program);
	CpuResumeIntr(oldstat);
	return buff;
}
