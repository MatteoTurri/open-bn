/*
 * DNAS2 module 70 protection shim, which descrambles and scrambles the self-modifying regions (dnas_prot.h).
 */

#include <sys/cachectl.h>
#include <sys/mman.h>

#include "dnas/dnas2selfmod.h"
#include "dnas2m70_descramble.h"
#include "dnas2m70_scramble.h"

#define PAGE_BYTES 4096

/* A region follows the 5 words of its descriptor; the first one is its flag, 0 while the region is scrambled. */
#define FLAG_OFFSET 20

/* The parameters of a region, in the data area of the table. */
typedef struct {
	/* 0x00 */ void *baseOff; /* from the base of the excluded offsets to the region */
	/* 0x04 */ void *nexcl;
	/* 0x08 */ int excl[1];
} dnas2_region_params;

static void dnas2_params70(unsigned int sel, void **baseOff, void **nexcl, void **excl);

/*
 * Descrambles the region that starts at label or, if bit 0 of flags is set, scrambles the one that ends there. The
 * other bits of flags are the number of the region in the table of the parameters, id is its list of transforms, and
 * maskedLen its length XORed with id.
 */
int __sce_dnas2_symbol70040(char *label, unsigned int maskedLen, unsigned int id, unsigned int flags)
{
	void *baseOff, *nexcl, *excl;
	unsigned int sel = flags >> 1;
	unsigned int scramble = flags & 1;
	unsigned int len = maskedLen ^ id;
	char *flag;
	char *page;
	unsigned int n;
	int off;

	if (scramble == 0)
		flag = label - FLAG_OFFSET;
	else
		flag = label - len - FLAG_OFFSET;

	off = (int)flag % PAGE_BYTES;
	page = flag - off;
	n = len + FLAG_OFFSET;
	mprotect(page, off + n, PROT_READ | PROT_WRITE | PROT_EXEC);

	if (scramble == 0) {
		*(int *)flag = (int)flag;
		dnas2_params70(sel, &baseOff, &nexcl, &excl);
		__sce_dnas2_symbol70037(label, label + len, label - (int)baseOff, id, nexcl, excl);
	} else {
		*(int *)flag = 0;
		dnas2_params70(sel, &baseOff, &nexcl, &excl);
		__sce_dnas2_symbol70041(label - len, label, (label - len) - (int)baseOff, id, nexcl, excl);
	}

	cacheflush(flag, len + FLAG_OFFSET, DCACHE);
	cacheflush(flag, len + FLAG_OFFSET, ICACHE);
	return mprotect(page, len + FLAG_OFFSET + off, PROT_READ | PROT_EXEC);
}

/* Looks up the parameters of the region sel; all zero if sel is 0 or not in the table. */
static void dnas2_params70(unsigned int sel, void **baseOff, void **nexcl, void **excl)
{
	dnas2_param_tbl *tbl;
	int dataOff;
	unsigned char *data = 0; /* redundant as written */

	if (sel != 0) {
		tbl = &__sce_dnas2_symbol70039;
		DNAS2_PARAM_FIND(tbl, sel, dataOff);
		if (dataOff >= 0) {
			DNAS2_PARAM_DATA(data, tbl, dataOff);
			*baseOff = ((dnas2_region_params *)data)->baseOff;
			*nexcl = ((dnas2_region_params *)data)->nexcl;
			*excl = ((dnas2_region_params *)data)->excl;
		} else
			DNAS2_PARAM_CLEAR(baseOff, nexcl, excl);
	} else
		DNAS2_PARAM_CLEAR(baseOff, nexcl, excl);
}
