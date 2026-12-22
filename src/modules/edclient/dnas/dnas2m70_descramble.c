/*
 * DNAS2 module 70 code scrambling: descrambles a region.
 */

#include "dnas2m70_descramble.h"
#include "dnas2m70_xform_desc.h"
#include "dnas2m70_transforms.h"

/* The inverses of the transforms, by their index in a descriptor. */
static DnasHandler dnas2_unscramble_ops[DNAS2_NUM_TRANSFORMS] = {
	(DnasHandler)__sce_dnas2_symbol70006,
	(DnasHandler)__sce_dnas2_symbol70008,
	(DnasHandler)__sce_dnas2_symbol70010,
	(DnasHandler)__sce_dnas2_symbol70012,
	(DnasHandler)__sce_dnas2_symbol70014,
	(DnasHandler)__sce_dnas2_symbol70000,
	(DnasHandler)__sce_dnas2_symbol70002,
	(DnasHandler)__sce_dnas2_symbol70004,
};

/*
 * As __sce_dnas2_symbol70041 (dnas2m70_scramble.c), with the inverse of each transform. The id that undoes a
 * scrambling lists the transforms in the reverse order.
 */
int __sce_dnas2_symbol70037(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = __sce_dnas2_symbol70026(id);
	int count = DNAS2_DESC_COUNT(desc);
	int i;

	for (i = 0; i < count; i++)
		dnas2_unscramble_ops[DNAS2_DESC_INDEX(desc, i)](start, end, base, nexcl, excl);
	return 0;
}
