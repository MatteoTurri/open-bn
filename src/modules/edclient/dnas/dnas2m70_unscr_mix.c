/*
 * DNAS2 module 70 code scrambling: the inverses of the transforms of dnas2m70_scr_mix.c.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* XOR with DNAS2_XOR1, rotation right by 13. */
int __sce_dnas2_symbol70000(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int xored = word ^ DNAS2_XOR1;

			*(int *)addr = DNAS2_ROTR(xored, 13);
		}
	}
	return 0;
}

/* Inverse permutation, XOR with DNAS2_XOR2, rotation right by 8. */
int __sce_dnas2_symbol70002(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int mixed = DNAS2_UNPERMUTE(word) ^ DNAS2_XOR2;

			*(int *)addr = DNAS2_ROTR(mixed, 8);
		}
	}
	return 0;
}
