/* The programs in the data of kpatch, each between <name> and <name>_end. */

#ifndef IMAGES_H
#define IMAGES_H

#include <eetypes.h>

/* The images of a ROM with the two versions of EELOAD (eeload/). */
extern u_int eeload100[];
extern u_int eeload100_end[];
extern u_int eeload101[];
extern u_int eeload101_end[];

/* The module of the IOP that starts the server of the MBR program (mbrserv/mbrstart.c). */
extern char iopmod[];
extern char iopmod_end[];

/* The buffer load that iop_patch() adds to LOADFILE (lbbyee.s): the instructions and the data it fills in. */
#define LBBYEE_SIZE         0x80        /* 16 bytes more than it has */
#define LBBYEE_LOAD_CALL    5           /* the call of LoadModuleBuffer */
#define LBBYEE_DATA_HI      7           /* the two halves of the address of its data */
#define LBBYEE_DATA_LO      9
#define LBBYEE_START_CALL   15          /* the call of StartModule */
#define LBBYEE_DATA         0x60        /* the offset of its data */
extern u_int lbbyee_stub[LBBYEE_SIZE / sizeof(u_int)];

#endif /* IMAGES_H */
