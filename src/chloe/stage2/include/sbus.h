/* The registers of the bus between the EE and the IOP. */

#ifndef SBUS_H
#define SBUS_H

#include <eetypes.h>

/* seen from the EE */
#define SBUS_SMFLG          ((volatile u_int *)0x1000f230)      /* flags of the IOP to the EE; written 1 clears */
#define SBUS_CTRL           ((volatile u_int *)0x1000f240)
#define SBUS_F2A0           ((volatile u_int *)0x1000f2a0)      /* its use is not known */

/* the control register in the address space of the IOP, through uncached kernel memory */
#define IOP_SBUS_CTRL       ((volatile u_int *)0xbd000040)

#define SBUS_SMFLG_BOOTEND  0x40000         /* the IOP has restarted */
#define SBUS_CTRL_SIF0_M    (0x01 << 5)     /* SIF0, from the IOP to the EE, has a transfer */
#define SBUS_CTRL_BUSY_M    (0x03 << 12)

#endif /* SBUS_H */
