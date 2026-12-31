/* The LoadExecPS2 that replaces the one of the ROM's OSDSYS (osdpatch.c). */

#ifndef OSDPATCH_H
#define OSDPATCH_H

#include <eetypes.h>

/* The address of the routine and of its arguments, past the end of OSDSYS. */
#define LOADEXEC_ADDR       0x4f0000

/* The linked routine, to be copied to LOADEXEC_ADDR. */
extern u_int osdpatch_image[];
extern u_int osdpatch_image_end[];

#endif /* OSDPATCH_H */
