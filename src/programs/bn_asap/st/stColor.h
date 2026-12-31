/*
 * The colors of ST.
 */

#ifndef STCOLOR_H
#define STCOLOR_H

#include <sys/types.h>

typedef struct {
	/* 0x00 */ u_int r : 8;
	/* 0x01 */ u_int g : 8;
	/* 0x02 */ u_int b : 8;
	/* 0x03 */ u_int a : 8; /* 0x80 is opaque */
} stTcolor; /* size = 0x4 */

/* The colors of the resources are aligned to a quadword, whatever their size. */
typedef stTcolor stTcolor1 __attribute__((aligned(16)));

/* A color for each corner of a rectangle: top left, top right, bottom left, bottom right. */
typedef struct {
	/* 0x00 */ stTcolor c[4];
} stTcolor4 __attribute__((aligned(16))); /* size = 0x10 */

#endif
