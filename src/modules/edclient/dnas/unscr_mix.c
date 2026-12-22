/*
 * DNAS2 kakin module (70) code scrambling: the inverses of the transforms of scr_mix.c.
 */

#include "exclusion.h"
#include "transforms.h"

/* XOR with DNAS2_XOR1, rotation right by 13. */
int dnas2_kakin_unscr_xor1_rotr13(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int xored = word ^ DNAS2_XOR1;

			*(int *)addr = DNAS2_ROTR(xored, 13);
		}
	}
	return 0;
}

/* Inverse permutation, XOR with DNAS2_XOR2, rotation right by 8. */
int dnas2_kakin_unscr_perm_xor2_rotr8(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int mixed = DNAS2_UNPERMUTE(word) ^ DNAS2_XOR2;

			*(int *)addr = DNAS2_ROTR(mixed, 8);
		}
	}
	return 0;
}
