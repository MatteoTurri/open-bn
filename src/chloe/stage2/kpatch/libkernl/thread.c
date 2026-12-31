/*
 * libkernl 2430: a priority-zero thread handles queue rotations and requests
 * to wake or suspend the interrupted thread.
 */

#include <eekernel.h>
#include "libkernl_internal.h"

enum {
	REQ_WAKEUP,
	REQ_ROTATE,
	REQ_SUSPEND
};

#define NREQ    512

struct top_arg {
	u_int requestOut;
	u_int requestIn;
	struct {
		u_char mode;
		u_char data; /* priority for REQ_ROTATE, thread id otherwise */
	} request[NREQ];
};

static int topId = 0;
static u_char topStack[0x400] __attribute__((aligned(16)));
static int topSema;
static struct top_arg topArg;

/* iGetThreadId(): a negative number is the entry for interrupt handlers */
#define iGetThreadIdInline(tid) \
    __asm__ volatile("addiu $3, $0, -47; syscall; daddu %0, $2, $0" : "=r"(tid) : : "$2", "$3")

static void topThread(void *arg)
{
	struct top_arg *targ = arg;
	u_int slot;

	while (1) {
		WaitSema(topSema);
		slot = targ->requestOut & (NREQ - 1);
		targ->requestOut = slot + 1;
		switch (targ->request[slot].mode) {
		case REQ_WAKEUP:
			WakeupThread(targ->request[slot].data);
			break;
		case REQ_ROTATE:
			RotateThreadReadyQueue(targ->request[slot].data);
			break;
		case REQ_SUSPEND:
			SuspendThread(targ->request[slot].data);
			break;
		default:
			kprintf("## internel error in libkernl.a!\n");
			break;
		}
	}
}

int InitThread(void)
{
	struct ThreadParam tp;
	struct SemaParam sp;

	if (topId > 0) {
		return -1;
	}
	sp.maxCount = 0xff; /* fewer than the requests of the queue */
	sp.initCount = 0;
	topSema = CreateSema(&sp);
	if (topSema < 0) {
		return -1;
	}
	tp.entry = topThread;
	tp.stack = topStack;
	tp.stackSize = sizeof(topStack);
	tp.gpReg = _gp;
	tp.initPriority = 0;
	topId = CreateThread(&tp);
	if (topId < 0) { /* NOTE: bug: topId stays negative, and the calls below take it as ready */
		DeleteSema(topSema);
		return -1;
	}
	topArg.requestOut = 0;
	topArg.requestIn = 0;
	StartThread(topId, &topArg);
	ChangeThreadPriority(GetThreadId(), 1);
	return topId;
}

#define QUEUE_REQUEST(op, value) \
    { \
        u_int slot = topArg.requestIn & (NREQ - 1); \
        topArg.requestIn = slot + 1; \
        topArg.request[slot].mode = (op); \
        topArg.request[slot].data = (value); \
        iSignalSema(topSema); \
    }

int iWakeupThread(int tid)
{
	int self;

	iGetThreadIdInline(self);
	if (self != tid) {
		return _iWakeupThread(tid);
	}
	if ((u_int)tid >= MAX_THREADS || !topId) {
		return -1;
	}
	QUEUE_REQUEST(REQ_WAKEUP, tid);
	return tid;
}

int iRotateThreadReadyQueue(int prio)
{
	if ((u_int)prio >= MAX_PRIORITY || !topId) {
		return -1;
	}
	QUEUE_REQUEST(REQ_ROTATE, prio);
	return prio;
}

int iSuspendThread(int tid)
{
	int self;

	iGetThreadIdInline(self);
	if (self != tid) {
		return _iSuspendThread(tid);
	}
	if ((u_int)tid >= MAX_THREADS || !topId) {
		return -1;
	}
	QUEUE_REQUEST(REQ_SUSPEND, tid);
	return tid;
}
