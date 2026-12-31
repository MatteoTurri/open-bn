/*
 * What unpack and romboot do to the processor on the way back to the ROM
 * kernel: the interrupts, the caches, the TLB, CP0 and the registers.
 */

#ifndef CPURESET_H
#define CPURESET_H

#include <cp0.h>

/* Sets the IE bit of Status. */
#define STATUS_IE_ON() \
    __asm__ volatile( \
        "sync\n" \
        "	mfc0	$8, $12\n" \
        "	ori	$8, $8, %0\n" \
        "	mtc0	$8, $12\n" \
        "	sync.p" \
        : : "i"(STATUS_IE) : "$8")

/* Clears IE, the operating mode and the mask of the timer in Status, and leaves the masks of INTC and the DMAC. */
#define STATUS_INTR_CLEAR() \
    __asm__ volatile( \
        "mfc0	$8, $12\n" \
        "	li	$9, %0\n" \
        "	sync.p\n" \
        "	and	$8, $8, $9\n" \
        "	mtc0	$8, $12\n" \
        "	sync.p" \
        : : "i"(~(STATUS_IM_TIMER | STATUS_IM_SW_M | STATUS_KSU_M | STATUS_IE)) : "$8", "$9")

/* Tries to turn the interrupts off and reads Status, whose EIE bit tells whether di worked. */
#define DI_READ_STATUS(status) \
    __asm__ volatile( \
        "di\n" \
        "	sync.p\n" \
        "	mfc0	%0, $12" \
        : "=r"(status))

/* Goes on running from the uncached segment. */
#define RUN_UNCACHED() \
    __asm__ volatile( \
        ".set	noreorder\n" \
        "	move	$8, $31\n" \
        "	bgezall	$0, 1f\n" \
        "	lui	$9, 0xa000\n" \
        "1:	or	$9, $9, $31\n" \
        "	addiu	$9, $9, 16\n" \
        "	jr	$9\n" \
        "	move	$31, $8\n" \
        "	.set	reorder" \
        : : : "$8", "$9")

/* Makes kseg0 uncached. Changes only two of the three bits of the field in Config. */
#define KSEG0_UNCACHED() \
    __asm__ volatile( \
        "mfc0	$8, $16\n" \
        "	li	$9, 0xfffffffc\n" \
        "	and	$8, $8, $9\n" \
        "	ori	$8, $8, %0\n" \
        "	mtc0	$8, $16\n" \
        "	sync.p" \
        : : "i"(CONFIG_K0_UNCACHED) : "$8", "$9")

/* Writes the data cache back and invalidates it, a line of each way at a time. */
#define DCACHE_WBINV_ALL() \
    __asm__ volatile( \
        ".set	noreorder\n" \
        "	move	$8, $0\n" \
        "	li	$9, %1\n" \
        "1:	sync\n" \
        "	cache	%0, 0($8)\n" \
        "	sync\n" \
        "	cache	%0, 1($8)\n" \
        "	sync\n" \
        "	addiu	$8, $8, %2\n" \
        "	bne	$8, $9, 1b\n" \
        "	nop\n" \
        "	.set	reorder" \
        : : "i"(CACHE_DXWBIN), "i"(DCACHE_WAY_SIZE), "i"(CACHE_LINE_SIZE) : "$8", "$9")

/* Invalidates the instruction cache, whose size (4 KB << IC) is in Config, and the branch target cache. */
#define ICACHE_INV_ALL() \
    __asm__ volatile( \
        ".set	noreorder\n" \
        "	mfc0	$9, $16\n" \
        "	li	$8, 1\n" \
        "	srl	$9, $9, 9\n" \
        "	andi	$9, $9, 7\n"        /* IC */ \
        "	addiu	$9, $9, 12\n" \
        "	sllv	$9, $8, $9\n" \
        "	srl	$9, $9, 1\n"        /* of a way */ \
        "	move	$8, $0\n" \
        "1:	sync.p\n" \
        "	cache	%0, 0($8)\n" \
        "	cache	%0, 1($8)\n" \
        "	sync.p\n" \
        "	addiu	$8, $8, %2\n" \
        "	sltu	$10, $8, $9\n" \
        "	bnez	$10, 1b\n" \
        "	nop\n" \
        "	nop\n" \
        "	sync.p\n" \
        "	cache	%1, 0($0)\n" \
        "	sync.p\n" \
        "	.set	reorder" \
        : : "i"(CACHE_IXIN), "i"(CACHE_BFH), "i"(CACHE_LINE_SIZE) : "$8", "$9", "$10")

/* Clears the timer, the performance counters and the breakpoints of CP0. */
#define CP0_CLEAR() \
    __asm__ volatile( \
        "mtc0	$0, $9\n"           /* Count */ \
        "	sync.p\n" \
        "	mtps	$0, 0\n" \
        "	sync.p\n" \
        "	mtpc	$0, 0\n" \
        "	sync.p\n" \
        "	mtpc	$0, 1\n" \
        "	sync.p\n" \
        "	mtbpc	$0\n" \
        "	sync.p\n" \
        "	mtdab	$0\n" \
        "	sync.p\n" \
        "	mtdabm	$0\n" \
        "	sync.p\n" \
        "	mtdvb	$0\n" \
        "	sync.p\n" \
        "	mtdvbm	$0\n" \
        "	sync.p\n" \
        "	mtiab	$0\n" \
        "	sync.p\n" \
        "	mtiabm	$0\n" \
        "	sync.p")

#define FPU_CLEAR() \
    __asm__ volatile( \
        "mtc1	$0, $f0\n" \
        "	mtc1	$0, $f1\n" \
        "	mtc1	$0, $f2\n" \
        "	mtc1	$0, $f3\n" \
        "	mtc1	$0, $f4\n" \
        "	mtc1	$0, $f5\n" \
        "	mtc1	$0, $f6\n" \
        "	mtc1	$0, $f7\n" \
        "	mtc1	$0, $f8\n" \
        "	mtc1	$0, $f9\n" \
        "	mtc1	$0, $f10\n" \
        "	mtc1	$0, $f11\n" \
        "	mtc1	$0, $f12\n" \
        "	mtc1	$0, $f13\n" \
        "	mtc1	$0, $f14\n" \
        "	mtc1	$0, $f15\n" \
        "	mtc1	$0, $f16\n" \
        "	mtc1	$0, $f17\n" \
        "	mtc1	$0, $f18\n" \
        "	mtc1	$0, $f19\n" \
        "	mtc1	$0, $f20\n" \
        "	mtc1	$0, $f21\n" \
        "	mtc1	$0, $f22\n" \
        "	mtc1	$0, $f23\n" \
        "	mtc1	$0, $f24\n" \
        "	mtc1	$0, $f25\n" \
        "	mtc1	$0, $f26\n" \
        "	mtc1	$0, $f27\n" \
        "	mtc1	$0, $f28\n" \
        "	mtc1	$0, $f29\n" \
        "	mtc1	$0, $f30\n" \
        "	mtc1	$0, $f31")

/* $3 to $31, all their 128 bits: part of the macros below */
#define GPR_CLEAR_3_31 \
        "	por	$3, $0, $0\n" \
        "	por	$4, $0, $0\n" \
        "	por	$5, $0, $0\n" \
        "	por	$6, $0, $0\n" \
        "	por	$7, $0, $0\n" \
        "	por	$8, $0, $0\n" \
        "	por	$9, $0, $0\n" \
        "	por	$10, $0, $0\n" \
        "	por	$11, $0, $0\n" \
        "	por	$12, $0, $0\n" \
        "	por	$13, $0, $0\n" \
        "	por	$14, $0, $0\n" \
        "	por	$15, $0, $0\n" \
        "	por	$16, $0, $0\n" \
        "	por	$17, $0, $0\n" \
        "	por	$18, $0, $0\n" \
        "	por	$19, $0, $0\n" \
        "	por	$20, $0, $0\n" \
        "	por	$21, $0, $0\n" \
        "	por	$22, $0, $0\n" \
        "	por	$23, $0, $0\n" \
        "	por	$24, $0, $0\n" \
        "	por	$25, $0, $0\n" \
        "	por	$26, $0, $0\n" \
        "	por	$27, $0, $0\n" \
        "	por	$28, $0, $0\n" \
        "	por	$29, $0, $0\n" \
        "	por	$30, $0, $0\n" \
        "	por	$31, $0, $0\n"

/* Jumps to addr with every register cleared but $2, which holds it. */
#define JUMP_CLEARED(addr) \
    __asm__ volatile( \
        ".set	noreorder\n" \
        "	.set	noat\n" \
        "	move	$2, %0\n" \
        "	por	$1, $0, $0\n" \
        GPR_CLEAR_3_31 \
        "	jr	$2\n" \
        "	nop\n" \
        "	.set	at\n" \
        "	.set	reorder" \
        : : "r"(addr))

/* Returns from the exception to addr, with interrupts off and the registers cleared. */
#define ERET_CLEARED(addr) \
    __asm__ volatile( \
        ".set	noreorder\n" \
        "	.set	noat\n" \
        "	di\n" \
        "	mtc0	%0, $14\n"          /* EPC */ \
        "	sync.p\n" \
        "	por	$1, $0, $0\n" \
        "	por	$2, $0, $0\n" \
        GPR_CLEAR_3_31 \
        "	eret\n" \
        "	nop\n" \
        "	.set	at\n" \
        "	.set	reorder" \
        : : "r"(addr))

/* Writes an entry of the TLB. */
#define TLB_WRITE(index, mask, hi, lo0, lo1) \
    __asm__ volatile( \
        "mtc0	$0, $6\n"           /* Wired */ \
        "	nop\n" \
        "	mtc0	%0, $0\n"           /* Index */ \
        "	nop\n" \
        "	mtc0	%1, $5\n"           /* PageMask */ \
        "	nop\n" \
        "	mtc0	%2, $10\n"          /* EntryHi */ \
        "	nop\n" \
        "	mtc0	%3, $2\n"           /* EntryLo0 */ \
        "	nop\n" \
        "	mtc0	%4, $3\n"           /* EntryLo1 */ \
        "	sync.p\n" \
        "	tlbwi\n" \
        "	sync.p\n" \
        "	nop" \
        : : "r"(index), "r"(mask), "r"(hi), "r"(lo0), "r"(lo1))

#endif /* CPURESET_H */
