/* thbase: threads. */

#ifndef IOP_THBASE_H
#define IOP_THBASE_H

#include <types.h>

struct ThreadParam {
	u_int attr;             /* TH_* */
	u_int option;
	void (*entry)();
	int stackSize;
	int initPriority;
};

#define TH_ASM              0x01000000      /* a thread written in assembly */
#define TH_C                0x02000000      /* a thread written in C */

int CreateThread(struct ThreadParam *param);
int StartThread(int thid, u_long arg);

#endif /* IOP_THBASE_H */
