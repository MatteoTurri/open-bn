/*
 * DNAS2 kakin module (70) code scrambling: the permutation of the bytes, two rotations and an XOR.
 */

#include "exclusion.h"
#include "transforms.h"

/* Permutation, rotation left by 13 and by 8, XOR with DNAS2_XOR1. */
int dnas2_kakin_scr_perm_rotl13_rotl8_xor1(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int permuted = DNAS2_PERMUTE(word);
			int rotated = DNAS2_ROTL(permuted, 13);

			*(int *)addr = DNAS2_ROTL(rotated, 8) ^ DNAS2_XOR1;
		}
	}
	return 0;
}
