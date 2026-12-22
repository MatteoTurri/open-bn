/*
 * DNAS2 module 70 code scrambling: the rotation left by 8.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Rotation left by 8. */
int __sce_dnas2_symbol70050(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTL(word, 8);
		}
	}
	return 0;
}
