/*
 * DNAS2 kakin module (70) code scrambling: the rotation left by 13.
 */

#include "exclusion.h"
#include "transforms.h"

/* Rotation left by 13. */
int dnas2_kakin_scr_rotl13(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTL(word, 13);
		}
	}
	return 0;
}
