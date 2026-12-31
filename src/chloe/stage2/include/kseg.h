/*
 * The kernel segments: the physical memory as the programs see it that run in
 * kernel mode without the TLB.
 */

#ifndef KSEG_H
#define KSEG_H

#include <eetypes.h>

#define KSEG0(a)        (0x80000000 | (a))      /* cached */
#define KSEG1(a)        (0xa0000000 | (a))      /* uncached */

/* a register defined with its physical address */
#define KSEG1_REG(reg)  (*(__typeof__(reg))KSEG1((u_int)(reg)))

/* the physical address of something in RAM */
#define PHYS_ADDR(p)    ((u_int)(p) & 0x0fffffff)

#endif /* KSEG_H */
