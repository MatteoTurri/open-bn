/*
 * DNAS2 kakin module (70) code scrambling: scrambles a region.
 */

#include "scramble.h"
#include "xform_desc.h"
#include "transforms.h"

/* The transforms, by their index in a descriptor. */
static DnasHandler dnas2_scramble_ops[DNAS2_NUM_TRANSFORMS] = {
	(DnasHandler)dnas2_kakin_scr_xor1,
	(DnasHandler)dnas2_kakin_scr_xor2,
	(DnasHandler)dnas2_kakin_scr_rotl13,
	(DnasHandler)dnas2_kakin_scr_rotl8,
	(DnasHandler)dnas2_kakin_scr_perm,
	(DnasHandler)dnas2_kakin_scr_rotl13_xor1,
	(DnasHandler)dnas2_kakin_scr_rotl8_xor2_perm,
	(DnasHandler)dnas2_kakin_scr_perm_rotl13_rotl8_xor1,
};

/* Scrambles [start, end) with the transforms of the descriptor of id; the rest are the arguments of the transforms. */
int dnas2_kakin_scramble(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = dnas2_kakin_xform_desc(id);
	int count = DNAS2_DESC_COUNT(desc);
	int i;

	for (i = 0; i < count; i++)
		dnas2_scramble_ops[DNAS2_DESC_INDEX(desc, i)](start, end, base, nexcl, excl);
	return 0;
}
