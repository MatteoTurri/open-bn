/*
 * DNAS2 content module (12) code scrambling: transform every word in [start, end) except those whose
 * offset from base appears in the exclusion list excl[0..nexcl).
 */

#include "exclusion.h"
#include "dnas/dnas2scramble.h"

/* XORs with 0x09F8ED17. */
int dnas2_content_unscr_xor1(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr = start;
	if (addr < end) {
		do {
			if (dnas2_content_not_excluded(addr - (int)base, nexcl, excl) > 0)
				*(unsigned int *)addr ^= 0x09F8ED17;
			addr += 4;
		} while (addr < end);
	}
	return 0;
}
