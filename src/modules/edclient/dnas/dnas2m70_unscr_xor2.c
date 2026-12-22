/*
 * DNAS2 module 70 code scrambling: the inverse of the XOR with DNAS2_XOR2.
 */

#include "dnas2m70_exclusion.h"
#include "dnas2m70_transforms.h"

/* XOR with DNAS2_XOR2. */
int __sce_dnas2_symbol70008(int start, int end, char *base, int nexcl, const int *excl)
{
	int addr;

	for (addr = start; addr < end; addr += 4) {
		if (__sce_dnas2_symbol70001(addr - (int)base, nexcl, excl) > 0) {
			int word = *(int *)addr;

			*(int *)addr = word ^ DNAS2_XOR2;
		}
	}
	return 0;
}
