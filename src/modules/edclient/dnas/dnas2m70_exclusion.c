/*
 * DNAS2 module 70 code scrambling: the test for the words that are left as they are.
 */

#include "dnas2m70_exclusion.h"

/* Returns 0 if offset is one of the nexcl entries of excl, 1 otherwise. */
int __sce_dnas2_symbol70001(int offset, int nexcl, const int *excl)
{
	int i;

	for (i = 0; i < nexcl; i++) {
		if (offset == excl[i])
			return 0;
	}
	return 1;
}
