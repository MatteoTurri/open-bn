/*
 * DNAS2 module 70 code scrambling: a rotation and an XOR, alone and with the permutation of the bytes.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Rotation left by 13, XOR with DNAS2_XOR1. */
int __sce_dnas2_symbol70017(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTL(word, 13) ^ DNAS2_XOR1;
		}
	}
	return 0;
}

/* Rotation left by 8, XOR with DNAS2_XOR2, permutation. */
int __sce_dnas2_symbol70019(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;
			int mixed = DNAS2_ROTL(word, 8) ^ DNAS2_XOR2;

			*(int *)addr = DNAS2_PERMUTE(mixed);
		}
	}
	return 0;
}
