/*
 * DNAS2 kakin module (70) code scrambling: the inverses of the two rotations and of the permutation of the bytes.
 */

#include "exclusion.h"
#include "transforms.h"

/* Rotation right by 13. */
int dnas2_kakin_unscr_rotr13(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTR(word, 13);
		}
	}
	return 0;
}

/* Rotation right by 8. */
int dnas2_kakin_unscr_rotr8(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTR(word, 8);
		}
	}
	return 0;
}

/* Inverse permutation of the bytes. */
int dnas2_kakin_unscr_perm(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (dnas2_kakin_not_excluded(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_UNPERMUTE(word);
		}
	}
	return 0;
}
