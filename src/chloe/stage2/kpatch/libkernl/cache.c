/* libkernl 2430: data cache maintenance by address range. */

#include <eekernel.h>
#include "libkernl_internal.h"

#define TAGLO_PAGE_M        0xfffff000  /* TagLo: the physical page of the line */

#define DCACHE_LINE(p) ((u_int)(p) & ~(CACHE_LINE_SIZE - 1))

/* an operation by index: bit 0 of the address selects the way */
#define DCACHE_INDEX_OP(op, way, index) \
    __asm__ volatile("sync; cache %0, " #way "(%1); sync" : : "i"(op), "r"(index))

/* Reads the physical address of a line, through TagLo. */
#define READ_LINE_ADDR(addr, way, index) \
    { \
        DCACHE_INDEX_OP(CACHE_DXLTG, way, index); \
        __asm__ volatile("mfc0 %0, $28" : "=r"(addr)); \
        (addr) = ((addr) & TAGLO_PAGE_M) + (index); \
    }

/* Writes back and invalidates the lines from start to end, that of end included. */
static void _sceSDC(u_int start, u_int end)
{
	int i;
	u_int addr;

	for (i = 0; i < DCACHE_WAY_SIZE; i += CACHE_LINE_SIZE) {
		READ_LINE_ADDR(addr, 0, i);
		if (addr >= start && addr <= end) {
			DCACHE_INDEX_OP(CACHE_DXWBIN, 0, i);
		}
		READ_LINE_ADDR(addr, 1, i);
		if (addr >= start && addr <= end) {
			DCACHE_INDEX_OP(CACHE_DXWBIN, 1, i);
		}
		__asm__ volatile("sync");
	}
}

void SyncDCache(void *start, void *end)
{
	int eie;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	_sceSDC(DCACHE_LINE(start), DCACHE_LINE(end));
	if (eie) {
		EI();
	}
}

void iSyncDCache(void *start, void *end)
{
	_sceSDC(DCACHE_LINE(start), DCACHE_LINE(end));
}

/* As _sceSDC, but the lines are dropped without writing them back. */
static void _sceIDC(u_int start, u_int end)
{
	int i;
	u_int addr;

	for (i = 0; i < DCACHE_WAY_SIZE; i += CACHE_LINE_SIZE) {
		READ_LINE_ADDR(addr, 0, i);
		if (addr >= start && addr <= end) {
			DCACHE_INDEX_OP(CACHE_DXIN, 0, i);
		}
		READ_LINE_ADDR(addr, 1, i);
		if (addr >= start && addr <= end) {
			DCACHE_INDEX_OP(CACHE_DXIN, 1, i);
		}
		__asm__ volatile("sync");
	}
}

void InvalidDCache(void *start, void *end)
{
	int eie;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DI();
	}
	_sceIDC(DCACHE_LINE(start), DCACHE_LINE(end));
	if (eie) {
		EI();
	}
}

void iInvalidDCache(void *start, void *end)
{
	_sceIDC(DCACHE_LINE(start), DCACHE_LINE(end));
}
