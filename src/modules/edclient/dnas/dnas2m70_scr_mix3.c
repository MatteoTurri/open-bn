/*
 * DNAS2 module 70 code scrambling: the permutation of the bytes, two rotations and an XOR.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Permutation, rotation left by 13 and by 8, XOR with DNAS2_XOR1. */
int __sce_dnas2_symbol70021(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int permuted = DNAS2_PERMUTE(word);
			int rotated = DNAS2_ROTL(permuted, 13);

			*(int *)addr = DNAS2_ROTL(rotated, 8) ^ DNAS2_XOR1;
		}
	}
	return 0;
}
