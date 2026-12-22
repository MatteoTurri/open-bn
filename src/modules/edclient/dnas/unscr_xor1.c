/*
 * DNAS2 kakin module (70) code scrambling: the inverse of the XOR with DNAS2_XOR1.
 */

#include "exclusion.h"
#include "transforms.h"

/* XOR with DNAS2_XOR1. */
int dnas2_kakin_unscr_xor1(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = word ^ DNAS2_XOR1;
		}
	}
	return 0;
}
