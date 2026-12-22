/*
 * DNAS2 module 70 code scrambling: the permutation of the bytes.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Permutation of the bytes. */
int __sce_dnas2_symbol70051(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_PERMUTE(word);
		}
	}
	return 0;
}
