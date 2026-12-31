/*
 * Decrypts the module in its data (mbrserv.c) and starts it.
 */

#include <kernel.h>
#include <modload.h>
#include "mbrimage.h"

#define IMAGE_KEY           0xcb807420  /* the first value of the rolling key */
#define ELF_MAGIC           0x464c457f  /* "\177ELF" */

#define ROL(x, n)           ((x) << (n) | (x) >> (32 - (n)))

int start(int argc, char **argv)
{
	u_int key = IMAGE_KEY;
	u_int *p;
	u_int plain;
	int modid;

	for (p = mbr_image; p < mbr_image_end; p++) {
		key = ROL(key, 5);
		plain = *p ^ ~key;
		key = ROL(key, 7);
		key = key + plain + *p;
		*p = plain;
	}

	/* The image has the size of the module in the place of the magic. */
	p = &mbr_image[MBR_IMAGE_MODULE];
	*p = ELF_MAGIC;
	modid = LoadModuleBuffer(p);
	if (modid >= 0) {
		StartModule(modid, "", 0, "", &modid);
	}
	return NO_RESIDENT_END;
}
