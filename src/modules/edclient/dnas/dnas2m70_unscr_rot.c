/*
 * DNAS2 module 70 code scrambling: the inverses of the two rotations and of the permutation of the bytes.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* Rotation right by 13. */
int __sce_dnas2_symbol70010(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTR(word, 13);
		}
	}
	return 0;
}

/* Rotation right by 8. */
int __sce_dnas2_symbol70012(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_ROTR(word, 8);
		}
	}
	return 0;
}

/* Inverse permutation of the bytes. */
int __sce_dnas2_symbol70014(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = DNAS2_UNPERMUTE(word);
		}
	}
	return 0;
}
