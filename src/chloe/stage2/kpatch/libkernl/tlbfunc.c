/*
 * libkernl 2430: the handlers of the TLB exceptions and of the others, called in user
 * mode by the entries of exception.s; the calls on the TLB, whose code is copied into
 * the kernel at start; the map of the memory of the consoles with 32 MB.
 */

#include <stddef.h>
#include <eekernel.h>
#include "libkernl_internal.h"

/* Cause register: exception codes */
#define EXC_MOD         1       /* TLB modification */
#define EXC_TLBL        2       /* TLB refill or invalid, load */
#define EXC_TLBS        3       /* the same, store */
#define EXC_TR          13      /* trap */

#define EXC_MAX         16

#define RAM_SIZE_32MB   0x2000000

#define TLB_KERNEL_NUM  13              /* the entries of kernel_tlb */

/* an address no program uses, for an entry left over */
#define UNUSED_HI(n)    (0xe0000000 + (n) * TLB_PAIR_SIZE)

/* The entries below the value of Wired are never replaced at random. */
#define CLEAR_WIRED()   __asm__ volatile("mtc0 $0, $6; sync.p")
#define SET_WIRED(v)    __asm__ volatile("mtc0 %0, $6; sync.p" : : "r"(v))

struct tlb_entry {
	u_int mask;             /* PageMask */
	u_int hi;               /* EntryHi */
	u_int lo0;              /* EntryLo0 */
	u_int lo1;              /* EntryLo1 */
};

struct tlb_map {
	int nkernel;            /* number of entries of each table */
	int ndefault;
	int nextended;
	int wired;              /* the entries of the first two, wired */
	struct tlb_entry *kernel;
	struct tlb_entry *defaults;
	struct tlb_entry *extended;
};

static int kCopy(u_int *dst, u_int *src, u_int size);

void *_tlb_handler = 0;
void *_debug_handlers[EXC_MAX] = { 0 };

/* The entries InitTLBFunctions() sets; the functions left out are those that SYS_LOOKUP returns. */
static struct syscall_ent SysEntry[] = {
	{ SYS_COPY, kCopy },
	{ SYS_LOOKUP, (void *)TLB_PATCH_ADDR },
	{ TLB_RETURN, _TLBReturn },
	{ TLB_PUT, NULL },
	{ TLB_SET, NULL },
	{ TLB_GET, NULL },
	{ TLB_PROBE, NULL },
	{ TLB_EXPAND, NULL },
};

static struct tlb_entry kernel_tlb[] = {
	{ 0x00000000, 0x70000000, 0x80000007, 0x00000007 }, /* scratchpad */
	{ 0x00006000, 0xffff8000, 0x00001e1f, 0x00001f1f }, /* RAM of the kernel, from 0x78000 */
	{ 0x00000000, 0x10000000, 0x00400017, 0x00400053 }, /* EE registers */
	{ 0x00000000, 0x10002000, 0x00400097, 0x004000d7 },
	{ 0x00000000, 0x10004000, 0x00400117, 0x00400157 },
	{ 0x00000000, 0x10006000, 0x00400197, 0x004001d7 },
	{ 0x00000000, 0x10008000, 0x00400217, 0x00400257 },
	{ 0x00000000, 0x1000a000, 0x00400297, 0x004002d7 },
	{ 0x00000000, 0x1000c000, 0x00400313, 0x00400357 },
	{ 0x00000000, 0x1000e000, 0x00400397, 0x004003d7 },
	{ 0x0001e000, 0x11000000, 0x00440017, 0x00440415 }, /* VU memory */
	{ 0x0001e000, 0x12000000, 0x00480017, 0x00480415 }, /* GS registers */
	{ 0x01ffe000, 0x1e000000, 0x00780017, 0x007c0017 }, /* ROM and registers of the IOP */
};

static struct tlb_entry default_tlb[] = {
	{ 0x0007e000, 0x00080000, 0x0000201f, 0x0000301f }, /* RAM, cached */
	{ 0x0007e000, 0x00100000, 0x0000401f, 0x0000501f },
	{ 0x0007e000, 0x00180000, 0x0000601f, 0x0000701f },
	{ 0x001fe000, 0x00200000, 0x0000801f, 0x0000c01f },
	{ 0x001fe000, 0x00400000, 0x0001001f, 0x0001401f },
	{ 0x001fe000, 0x00600000, 0x0001801f, 0x0001c01f },
	{ 0x007fe000, 0x00800000, 0x0002001f, 0x0003001f },
	{ 0x007fe000, 0x01000000, 0x0004001f, 0x0005001f },
	{ 0x007fe000, 0x01800000, 0x0006001f, 0x0007001f },
	{ 0x0007e000, 0x20080000, 0x00002017, 0x00003017 }, /* RAM, uncached */
	{ 0x0007e000, 0x20100000, 0x00004017, 0x00005017 },
	{ 0x0007e000, 0x20180000, 0x00006017, 0x00007017 },
	{ 0x001fe000, 0x20200000, 0x00008017, 0x0000c017 },
	{ 0x001fe000, 0x20400000, 0x00010017, 0x00014017 },
	{ 0x001fe000, 0x20600000, 0x00018017, 0x0001c017 },
	{ 0x007fe000, 0x20800000, 0x00020017, 0x00030017 },
	{ 0x007fe000, 0x21000000, 0x00040017, 0x00050017 },
	{ 0x007fe000, 0x21800000, 0x00060017, 0x00070017 },
};

static struct tlb_entry extended_tlb[] = {
	{ 0x0007e000, 0x30100000, 0x0000403f, 0x0000503f }, /* RAM, uncached accelerated */
	{ 0x0007e000, 0x30180000, 0x0000603f, 0x0000703f },
	{ 0x001fe000, 0x30200000, 0x0000803f, 0x0000c03f },
	{ 0x001fe000, 0x30400000, 0x0001003f, 0x0001403f },
	{ 0x001fe000, 0x30600000, 0x0001803f, 0x0001c03f },
	{ 0x007fe000, 0x30800000, 0x0002003f, 0x0003003f },
	{ 0x007fe000, 0x31000000, 0x0004003f, 0x0005003f },
	{ 0x007fe000, 0x31800000, 0x0006003f, 0x0007003f },
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static struct tlb_map tlb_map = {
	COUNT(kernel_tlb),
	COUNT(default_tlb),
	COUNT(extended_tlb),
	0,
	kernel_tlb,
	default_tlb,
	extended_tlb,
};

/* Installs one handler for the three TLB exceptions. */
void *SetTLBHandler(void *handler)
{
	_tlb_handler = handler;
	SetVTLBRefillHandler(EXC_MOD, _TLBException);
	SetVTLBRefillHandler(EXC_TLBL, _TLBException);
	SetVTLBRefillHandler(EXC_TLBS, _TLBException);
	return handler;
}

/* Installs the handler of an exception; returns the previous one, or -1 if the code is not valid. */
void *SetDebugHandler(int code, void *handler)
{
	void *old;

	if (code < EXC_MOD || code > EXC_TR) {
		return (void *)-1;
	}
	old = _debug_handlers[code];
	_debug_handlers[code] = handler;
	if (code >= EXC_MOD && code <= EXC_TLBS) {
		SetVTLBRefillHandler(code, _DebugException);
	} else {
		SetVCommonHandler(code, _DebugException);
	}
	return old;
}

/* Runs kCopy in kernel mode. */
static void Copy(void *dst, void *src, int size)
{
	SYSCALL(SYS_COPY);
}

/* Copies whole words into kernel memory. */
static int kCopy(u_int *dst, u_int *src, u_int size)
{
	u_int i;

	size >>= 2;
	for (i = 0; i < size; i++) {
		*dst++ = *src++;
	}
	return 0;
}

/* Returns the function of an entry in the code copied into the kernel. */
static void *GetEntryAddress(int num)
{
	SYSCALL(SYS_LOOKUP);
}

/* Sets an entry of the table of the system calls. */
static void setup(int num, void *func)
{
	SYSCALL(SYS_SETUP);
}

void InitTLBFunctions(void)
{
	u_int i;

	setup(SysEntry[0].num, SysEntry[0].func);
	Copy((void *)TLB_PATCH_ADDR, tlb_srcfile, sizeof(tlb_srcfile));
	FlushCache(WRITEBACK_DCACHE);
	FlushCache(INVALIDATE_ICACHE);
	setup(SysEntry[1].num, SysEntry[1].func);
	setup(SysEntry[2].num, SysEntry[2].func);
	for (i = 3; i < COUNT(SysEntry); i++) {
		setup(SysEntry[i].num, GetEntryAddress(SysEntry[i].num));
	}
}

int PutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	SYSCALL(TLB_PUT);
}

int iPutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	SYSCALL(-TLB_PUT);
}

int _SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	SYSCALL(TLB_SET);
}

/* Refuses the entries of the kernel. */
int SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	if (index < TLB_KERNEL_NUM || index >= TLB_ENTRIES) {
		return -1;
	}
	return _SetTLBEntry(index, mask, hi, lo0, lo1);
}

int iSetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1)
{
	SYSCALL(-TLB_SET);
}

int GetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1)
{
	SYSCALL(TLB_GET);
}

int iGetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1)
{
	SYSCALL(-TLB_GET);
}

int ProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1)
{
	SYSCALL(TLB_PROBE);
}

int iProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1)
{
	SYSCALL(-TLB_PROBE);
}

int ExpandScratchPad(u_int page)
{
	SYSCALL(TLB_EXPAND);
}

int InitTLB(void)
{
	if (GetMemorySize() == RAM_SIZE_32MB) {
		return InitTLB32MB();
	}
	return _InitTLB();
}

/* Maps the memory of a console with 32 MB; returns the number of entries used. */
int InitTLB32MB(void)
{
	register int n __asm__("$25"); /* _SetTLBEntry() does not change it */
	struct tlb_entry *e;
	int i, end;

	kprintf("# TLB spad=0 kernel=1:%d default=%d:%d extended=%d:%d\n", tlb_map.nkernel - 1, tlb_map.nkernel,
	    tlb_map.nkernel + tlb_map.ndefault - 1, tlb_map.nkernel + tlb_map.ndefault,
	    tlb_map.nkernel + tlb_map.ndefault + tlb_map.nextended - 1);
	CLEAR_WIRED();

	end = tlb_map.nkernel;
	n = 0;
	if (end > TLB_ENTRIES) {
		kprintf("# TLB over flow (1)");
		Exit(1);
	}
	for (e = tlb_map.kernel; n < end; n++, e++) {
		_SetTLBEntry(n, e->mask, e->hi, e->lo0, e->lo1);
	}
	end = n + tlb_map.ndefault;
	if (end > TLB_ENTRIES) {
		kprintf("# TLB over flow (2)");
		Exit(1);
	}
	for (e = tlb_map.defaults; n < end; n++, e++) {
		_SetTLBEntry(n, e->mask, e->hi, e->lo0, e->lo1);
	}
	tlb_map.wired = n;
	SET_WIRED(n);
	if (tlb_map.nextended > 0) {
		end = n + tlb_map.nextended;
		if (end > TLB_ENTRIES) {
			kprintf("# TLB over flow (3)");
			Exit(1);
		}
		for (e = tlb_map.extended; n < end; n++, e++) {
			_SetTLBEntry(n, e->mask, e->hi, e->lo0, e->lo1);
		}
	}
	/* The others get addresses no program uses, all different. */
	for (i = n; i < TLB_ENTRIES; i++) {
		_SetTLBEntry(i, 0, UNUSED_HI(i), 0, 0);
	}
	return n;
}
