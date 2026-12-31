/* sifman: DMA transfers from the IOP to the EE. */

#ifndef IOP_SIF_H
#define IOP_SIF_H

#include <types.h>

/* a transfer: from data (IOP) to addr (EE) */
typedef struct {
	u_int data;
	u_int addr;
	u_int size;
	u_int mode;
} sceSifDmaData;

/* Returns the id of the transfer, or 0 if the queue is full */
u_int sceSifSetDma(sceSifDmaData *sdd, int len);
/* Negative once the transfer has ended */
int sceSifDmaStat(u_int id);

#endif /* IOP_SIF_H */
