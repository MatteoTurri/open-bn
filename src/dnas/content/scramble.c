/*
 * DNAS2 content module (12): table dispatcher dnas2_content_scramble (same scheme as auth/scramble.c).
 */

#include "scramble.h"
#include "xform_desc.h"
#include "dnas/dnas2scramble.h"

/* The transforms, selected by the 4-bit fields of a descriptor. */
static DnasHandler dnas2_scramble_ops[8] = {
	(DnasHandler)dnas2_content_scr_xor1,
	(DnasHandler)dnas2_content_scr_xor2,
	(DnasHandler)dnas2_content_scr_rotl13,
	(DnasHandler)dnas2_content_scr_rotl8,
	(DnasHandler)dnas2_content_scr_perm,
	(DnasHandler)dnas2_content_scr_rotl13_xor1,
	(DnasHandler)dnas2_content_scr_rotl8_xor2_perm,
	(DnasHandler)dnas2_content_scr_perm_rotl13_rotl8_xor1,
};

/* Scrambles [start, end) with the transforms listed in the descriptor of `id` (see auth/scramble.c). */
int dnas2_content_scramble(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = dnas2_content_xform_desc(id);
	int count = (int)((unsigned int)desc >> 28);
	int i = 0;

	if (count != 0) {
		do {
			dnas2_scramble_ops[(desc >> (i * 4)) & 0xF](start, end, base, nexcl, excl);
			i++;
		} while (i < count);
	}
	return 0;
}
