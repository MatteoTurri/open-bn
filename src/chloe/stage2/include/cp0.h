/*
 * The bits of the CP0 registers, the caches and the operations of the cache
 * instruction. Only plain macros: the assembly sources can include it.
 */

#ifndef CP0_H
#define CP0_H

/* the registers, as operands of the assembly sources */
#define C0_BADVADDR         $8
#define C0_STATUS           $12
#define C0_CAUSE            $13
#define C0_EPC              $14
#define C0_CONFIG           $16
#define C0_BADPADDR         $23

/* Status */
#define STATUS_IE           0x00000001      /* interrupts enabled, with EIE */
#define STATUS_EXL          0x00000002      /* exception level */
#define STATUS_KSU_M        0x00000018      /* operating mode, 0 for the kernel's */
#define STATUS_KSU_USER     0x00000010
#define STATUS_IM_SW_M      0x00000300      /* the software interrupts of other MIPS processors, which the EE lacks */
#define STATUS_IM_TIMER     0x00008000      /* interrupt of the CP0 timer enabled */
#define STATUS_EIE          0x00010000      /* what ei and di change */
#define STATUS_CU_M         0xf0000000      /* coprocessors usable */

/* Config */
#define CONFIG_K0_UNCACHED  0x00000002      /* the caching of kseg0, in the low three bits */

/* EntryLo0 and EntryLo1 */
#define ENTRYLO_G           0x00000001      /* global: any address space */
#define ENTRYLO_V           0x00000002      /* valid */
#define ENTRYLO_D           0x00000004      /* writable */
#define ENTRYLO_UNCACHED    0x00000010
#define ENTRYLO_CACHED      0x00000018
#define ENTRYLO_SPRAM       0x80000000      /* EntryLo0: the scratchpad */

#define TLB_ENTRIES         48
#define TLB_PAIR_SIZE       0x2000          /* an entry maps two pages of 4 KB */

/* EntryHi: the pair of pages of an address */
#define ENTRYHI_VPN2(addr)  ((addr) & ~(TLB_PAIR_SIZE - 1))

/* The caches have two ways, chosen by bit 0 of the address of an operation by index. */
#define CACHE_LINE_SIZE     64
#define DCACHE_WAY_SIZE     0x1000

/* the operations of the cache instruction */
#define CACHE_IXIN          0x07            /* invalidate a line of the instruction cache, by index */
#define CACHE_BFH           0x0c            /* flush the branch target cache */
#define CACHE_DXLTG         0x10            /* load the tag of a line of the data cache, by index */
#define CACHE_DXWBIN        0x14            /* write back and invalidate a line of the data cache, by index */
#define CACHE_DXIN          0x16            /* invalidate a line of the data cache, by index */
#define CACHE_DHWBIN        0x18            /* write back and invalidate the line of an address, if it is there */

#endif /* CP0_H */
