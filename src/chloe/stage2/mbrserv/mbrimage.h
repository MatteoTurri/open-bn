/* The encrypted module that mbrstart.c starts, made at build time. */

#ifndef MBRIMAGE_H
#define MBRIMAGE_H

#include <types.h>

#define MBR_IMAGE_MODULE    16      /* the word the module starts at; those before it are filler */

extern u_int mbr_image[];
extern u_int mbr_image_end[];

#endif /* MBRIMAGE_H */
