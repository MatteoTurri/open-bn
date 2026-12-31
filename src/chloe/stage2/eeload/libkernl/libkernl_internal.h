/* libkernl: what its objects share. */

#ifndef LIBKERNL_INTERNAL_H
#define LIBKERNL_INTERNAL_H

#include <eetypes.h>
#include <kmode.h>

/* the same memory, not through the cache */
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))

/* Interrupts off and on, in line. di may not take effect at once: repeats until EIE reads clear. */
#define DISABLE_INTERRUPTS() { \
	u_int status; \
	do { \
		__asm__ volatile("di"); \
		__asm__ volatile("sync.p"); \
		READ_STATUS(status); \
	} while (status & STATUS_EIE); \
}
#define ENABLE_INTERRUPTS() __asm__ volatile("ei")

/* the busy wait between the tries to bind a server */
#define SIF_RETRY_DELAY 0x100000

/* SIF_CMDC_INIT_CMD options */
#define SIF_INIT_CMD 0
#define SIF_INIT_RPC 1

#define PACKET_F_ALLOC  0x01    /* in rec_id of a packet of the RPC: the packet is in use */

#endif /* LIBKERNL_INTERNAL_H */
