/*
 * The font of the Japanese characters: a file with one character, empty.
 */

#include "stdDrawJChar.h"

/* clang-format off */
u_char stdFontDataJ[366] = {
	'F', 'B', 'J', '2', 0, 1, 1, 0, 4,
	0, /* 4 bits per pixel */
	0, 0,
	16, 0, 0, 0, /* offset of the table */
	1, 0, 0, 0, /* number of characters */
	0x5E, 1, 0, 0, /* size of the table and of the image */
	12, 0, 0, 0, /* offset of the image in the table */
};
/* clang-format on */
