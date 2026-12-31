/* What romboot leaves in memory for kpatch. */

#ifndef BOOTINFO_H
#define BOOTINFO_H

#include <eetypes.h>

#define BOOT_INFO_ADDR  0x01000000      /* physical */

/* The pointers are physical addresses. */
struct boot_info {
	u_char *romver;         /* the file ROMVER of the ROM, "0100JC20000117" */
	int argc;               /* the arguments of the program read from the disk */
	char **argv;
};

#endif /* BOOTINFO_H */
