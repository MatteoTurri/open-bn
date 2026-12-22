/*
 * DNAS2 module 70 code scrambling: the rotation left by 13.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Rotation left by 13. */
int __sce_dnas2_symbol70049(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTL(word, 13);
		}
	}
	return 0;
}
