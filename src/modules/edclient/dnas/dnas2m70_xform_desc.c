/*
 * DNAS2 module 70 code scrambling: makes a descriptor.
 */

#include "dnas2m70_xform_desc.h"

/* Makes the descriptor of an id, with the same fields: takes them modulo 8, and a count of 0 as 5. */
int __sce_dnas2_symbol70026(int id)
{
	int top = (id >> 28) & 0xf;
	int count;
	unsigned int desc = 0;
	int i;

	if (top & 7)
		count = top % 8;
	else
		count = 5;
	for (i = 0; i < DNAS2_DESC_MAX_COUNT; i++)
		desc |= (DNAS2_DESC_INDEX(id, i) % DNAS2_NUM_TRANSFORMS) << (i * 4);
	return (desc & 0x0fffffff) /* redundant as written */
	    | (count << 28);
}
