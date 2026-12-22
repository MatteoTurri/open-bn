/*
 * DNAS2 kakin module (70) code scrambling: the permutation of the bytes.
 */

#include "exclusion.h"
#include "transforms.h"

/* Permutation of the bytes. */
int dnas2_kakin_scr_perm(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_PERMUTE(word);
		}
	}
	return 0;
}
