/*
 * DNAS2 module 70 code scrambling: the inverse of the transform of dnas2m70_scr_mix3.c.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* XOR with DNAS2_XOR1, rotation right by 8 and by 13, inverse permutation. */
int __sce_dnas2_symbol70004(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int xored = word ^ DNAS2_XOR1;
			int rotated8 = DNAS2_ROTR(xored, 8);
			int rotated21 = DNAS2_ROTR(rotated8, 13);

			*(int *)addr = DNAS2_UNPERMUTE(rotated21);
		}
	}
	return 0;
}
