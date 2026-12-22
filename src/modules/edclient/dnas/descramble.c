/*
 * DNAS2 kakin module (70) code scrambling: descrambles a region.
 */

#include "descramble.h"
#include "xform_desc.h"
#include "transforms.h"

/* The inverses of the transforms, by their index in a descriptor. */
static DnasHandler dnas2_unscramble_ops[DNAS2_NUM_TRANSFORMS] = {
	(DnasHandler)dnas2_kakin_unscr_xor1,
	(DnasHandler)dnas2_kakin_unscr_xor2,
	(DnasHandler)dnas2_kakin_unscr_rotr13,
	(DnasHandler)dnas2_kakin_unscr_rotr8,
	(DnasHandler)dnas2_kakin_unscr_perm,
	(DnasHandler)dnas2_kakin_unscr_xor1_rotr13,
	(DnasHandler)dnas2_kakin_unscr_perm_xor2_rotr8,
	(DnasHandler)dnas2_kakin_unscr_xor1_rotr8_rotr13_perm,
};

/*
 * As dnas2_kakin_scramble (scramble.c), with the inverse of each transform. The id that undoes a
 * scrambling lists the transforms in the reverse order.
 */
int dnas2_kakin_descramble(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = dnas2_kakin_xform_desc(id);
	int count = DNAS2_DESC_COUNT(desc);
	int i;

	for (i = 0; i < count; i++)
		dnas2_unscramble_ops[DNAS2_DESC_INDEX(desc, i)](start, end, base, nexcl, excl);
	return 0;
}
