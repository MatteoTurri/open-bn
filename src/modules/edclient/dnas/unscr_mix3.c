/*
 * DNAS2 kakin module (70) code scrambling: the inverse of the transform of scr_mix3.c.
 */

#include "exclusion.h"
#include "transforms.h"

/* XOR with DNAS2_XOR1, rotation right by 8 and by 13, inverse permutation. */
int dnas2_kakin_unscr_xor1_rotr8_rotr13_perm(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int xored = word ^ DNAS2_XOR1;
			int rotated8 = DNAS2_ROTR(xored, 8);
			int rotated21 = DNAS2_ROTR(rotated8, 13);

			*(int *)addr = DNAS2_UNPERMUTE(rotated21);
		}
	}
	return 0;
}
