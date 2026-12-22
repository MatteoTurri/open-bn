/*
 * DNAS2 module 70 code scrambling: scrambles a region.
 */

#include "dnas2m70_scramble.h"
#include "dnas2m70_xform_desc.h"
#include "dnas2m70_transforms.h"

/* The transforms, by their index in a descriptor. */
static DnasHandler dnas2_scramble_ops[DNAS2_NUM_TRANSFORMS] = {
	(DnasHandler)__sce_dnas2_symbol70023,
	(DnasHandler)__sce_dnas2_symbol70025,
	(DnasHandler)__sce_dnas2_symbol70049,
	(DnasHandler)__sce_dnas2_symbol70050,
	(DnasHandler)__sce_dnas2_symbol70051,
	(DnasHandler)__sce_dnas2_symbol70017,
	(DnasHandler)__sce_dnas2_symbol70019,
	(DnasHandler)__sce_dnas2_symbol70021,
};

/* Scrambles [start, end) with the transforms of the descriptor of id; the rest are the arguments of the transforms. */
int __sce_dnas2_symbol70041(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = __sce_dnas2_symbol70026(id);
	int count = DNAS2_DESC_COUNT(desc);
	int i;

	for (i = 0; i < count; i++)
		dnas2_scramble_ops[DNAS2_DESC_INDEX(desc, i)](start, end, base, nexcl, excl);
	return 0;
}
