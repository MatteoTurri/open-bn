/* libkernl 2430: the calls on the TLB, which InitTLBFunctions copies into the kernel. */

#include <stddef.h>
#include <eekernel.h>
#include "../libkernl_internal.h"

/* EntryHi: the highest four bits of the address */
#define SEGMENT(hi)     (((hi) >> 24) & 0xf0)

#define PAGE_SIZE       0x1000
#define PAGE_MASK       (~(PAGE_SIZE - 1))

/* EntryLo of a page of RAM */
#define ENTRYLO(addr)   ((((addr) & PAGE_MASK) >> 6) | ENTRYLO_CACHED | ENTRYLO_D | ENTRYLO_V | ENTRYLO_G)

/* the pages after the 16 KB of the scratchpad */
#define SPR_EXPAND_ADDR 0x70004000

/* an address no program uses, for an entry taken away */
#define UNUSED_HI(n)    (0xe0010000 + (n) * TLB_PAIR_SIZE)

/* the memory of the kernel, not given to the scratchpad */
#define KERNEL_END      0x100000

#define SYNC_P()        __asm__ volatile("sync.p")
#define TLBP()          __asm__ volatile("sync.p; tlbp; sync.p")
#define TLBR()          __asm__ volatile("sync.p; tlbr; sync.p")
#define TLBWR()         __asm__ volatile("sync.p; tlbwr; sync.p")
#define TLBWI()         __asm__ volatile("sync.p; tlbwi; sync.p")

#define SET_INDEX(v)    __asm__ volatile("mtc0 %0, $0" : : "r"(v))
#define SET_ENTRYLO0(v) __asm__ volatile("mtc0 %0, $2" : : "r"(v))
#define SET_ENTRYLO1(v) __asm__ volatile("mtc0 %0, $3" : : "r"(v))
#define SET_PAGEMASK(v) __asm__ volatile("mtc0 %0, $5" : : "r"(v))
#define SET_WIRED(v)    __asm__ volatile("mtc0 %0, $6" : : "r"(v))
#define SET_ENTRYHI(v)  __asm__ volatile("mtc0 %0, $10" : : "r"(v))

#define CLEAR_ENTRYLO0() __asm__ volatile("mtc0 $0, $2")
#define CLEAR_ENTRYLO1() __asm__ volatile("mtc0 $0, $3")
#define CLEAR_PAGEMASK() __asm__ volatile("mtc0 $0, $5")

#define GET_INDEX(v)    __asm__ volatile("mfc0 %0, $0" : "=r"(v))
#define GET_ENTRYLO0(v) __asm__ volatile("mfc0 %0, $2" : "=r"(v))
#define GET_ENTRYLO1(v) __asm__ volatile("mfc0 %0, $3" : "=r"(v))
#define GET_PAGEMASK(v) __asm__ volatile("mfc0 %0, $5" : "=r"(v))
#define GET_WIRED(v)    __asm__ volatile("mfc0 %0, $6" : "=r"(v))
#define GET_ENTRYHI(v)  __asm__ volatile("mfc0 %0, $10" : "=r"(v))

int PutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1);
int SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1);
int GetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1);
int ProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1);
int ExpandScratchPad(u_int page);

static struct syscall_ent Entries[] = {
	{ TLB_PUT, PutTLBEntry },
	{ TLB_SET, SetTLBEntry },
	{ TLB_GET, GetTLBEntry },
	{ TLB_PROBE, ProbeTLBEntry },
	{ TLB_EXPAND, ExpandScratchPad },
};

/* Returns the function of an entry of the table of the system calls. */
void *GetEntryAddress(int num)
{
	u_int i;

	for (i = 0; i < sizeof(Entries) / sizeof(Entries[0]); i++) {
		if (num == Entries[i].num) {
			return Entries[i].func;
		}
	}
	return NULL;
}

/* Writes an entry at random among those not wired and returns its index, or -1 if hi is not of RAM. */
int PutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	int index;

	switch (SEGMENT(hi)) {
	case 0x00:
	case 0x20:
	case 0x30:
	case 0x40:
		break;
	case 0x10:      /* the registers */
	case 0x50:
	case 0x70:      /* the scratchpad */
	default:
		return -1;
	}
	SET_PAGEMASK(mask);
	SET_ENTRYHI(hi);
	SET_ENTRYLO0(lo0);
	SET_ENTRYLO1(lo1);
	TLBWR();
	__asm__ volatile("tlbp; sync.p");
	GET_INDEX(index);
	return index;
}

int SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	if ((u_int)index >= TLB_ENTRIES) {
		return -1;
	}
	SET_INDEX(index);
	SET_PAGEMASK(mask);
	SET_ENTRYHI(hi);
	SET_ENTRYLO0(lo0);
	SET_ENTRYLO1(lo1);
	TLBWI();
	return index;
}

int GetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1)
{
	if ((u_int)index >= TLB_ENTRIES) {
		return -1;
	}
	SET_INDEX(index);
	TLBR();
	GET_PAGEMASK(*mask);
	GET_ENTRYHI(*hi);
	GET_ENTRYLO0(*lo0);
	GET_ENTRYLO1(*lo1);
	return index;
}

/* Returns the index of the entry of an address, or -1. */
int ProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1)
{
	int index;

	SET_ENTRYHI(hi);
	TLBP();
	GET_INDEX(index);
	if (index < 0) {
		index = -1;
	} else {
		__asm__ volatile("tlbr; sync.p");
		GET_PAGEMASK(*mask);
		GET_ENTRYLO0(*lo0);
		GET_ENTRYLO1(*lo1);
	}
	return index;
}

/*
 * Maps two pages of RAM after the scratchpad, or takes them away if page is 0. Returns the index of their entry, 0 if
 * it takes them away, or -1 if page is not valid.
 */
int ExpandScratchPad(u_int page)
{
	u_int mask, lo0, lo1;
	u_int hi;
	int index;
	int n;

	if ((page & (PAGE_SIZE - 1)) || (page > 0 && page < KERNEL_END)) {
		return -1;
	}
	index = ProbeTLBEntry(SPR_EXPAND_ADDR, &mask, &lo0, &lo1);
	if (index < 0) {
		if (page == 0) {
			return 0;
		}
		GET_WIRED(index);
		SET_WIRED(index + 1);
		SYNC_P();
	} else if (page == 0) {
		n = index - 1;
		hi = UNUSED_HI(n);
		GET_WIRED(n);
		n--;
		SET_WIRED(n);
		SET_INDEX(index);
		CLEAR_PAGEMASK();
		SET_ENTRYHI(hi);
		CLEAR_ENTRYLO0();
		CLEAR_ENTRYLO1();
		TLBWI();
		return 0;
	}
	mask = 0;
	hi = SPR_EXPAND_ADDR;
	lo0 = ENTRYLO(page);
	lo1 = ENTRYLO(page + PAGE_SIZE);
	SET_INDEX(index);
	SET_PAGEMASK(mask);
	SET_ENTRYHI(hi);
	SET_ENTRYLO0(lo0);
	SET_ENTRYLO1(lo1);
	TLBWI();
	return index;
}
