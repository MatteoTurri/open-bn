/* DEV9, the expansion bus: its controller, and SPEED, the chip of the device on it. */

#ifndef DEV9_H
#define DEV9_H

#include <eetypes.h>

#define DEV9_REV            ((volatile u_char *)0x1f80146e)
#define DEV9_REV_TYPE_M     0xf0
#define DEV9_TYPE_PCMCIA    0x20            /* CXD9566, the PC card slot of the SCPH-18000 */
#define DEV9_TYPE_EXPBAY    0x30            /* CXD9611, the expansion bay */

/* one register for each type of controller */
#define DEV9_PCMCIA_147E    ((volatile u_char *)0x1f80147e)
#define DEV9_EXPBAY_1466    ((volatile u_char *)0x1f801466)

#define SPD_INTR_MASK       ((volatile u_short *)0x1400002a)    /* the interrupts of SPEED enabled */

#endif /* DEV9_H */
