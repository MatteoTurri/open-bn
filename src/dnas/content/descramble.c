/*
 * DNAS2 content module (12): table dispatcher dnas2_content_descramble (same scheme as auth/scramble.c).
 */

#include "descramble.h"
#include "xform_desc.h"
#include "dnas/dnas2scramble.h"

/* The inverse transforms, selected by the 4-bit fields of a descriptor. */
static DnasHandler dnas2_unscramble_ops[8] = {
	(DnasHandler)dnas2_content_unscr_xor1,
	(DnasHandler)dnas2_content_unscr_xor2,
	(DnasHandler)dnas2_content_unscr_rotr13,
	(DnasHandler)dnas2_content_unscr_rotr8,
	(DnasHandler)dnas2_content_unscr_perm,
	(DnasHandler)dnas2_content_unscr_xor1_rotr13,
	(DnasHandler)dnas2_content_unscr_perm_xor2_rotr8,
	(DnasHandler)dnas2_content_unscr_xor1_rotr8_rotr13_perm,
};

/* Undoes the scrambling of [start, end) with the inverse transforms listed in the descriptor of `id`. */
int dnas2_content_descramble(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = dnas2_content_xform_desc(id);
	int count = (int)((unsigned int)desc >> 28);
	int i = 0;

	if (count != 0) {
		do {
			dnas2_unscramble_ops[(desc >> (i * 4)) & 0xF](start, end, base, nexcl, excl);
			i++;
		} while (i < count);
	}
	return 0;
}
