/*
 * decrypt: the entry of stage 2. Decrypts unpack, which follows it, with DES
 * and calls it with the arguments stage 1 stores here.
 */

	.set	noat
	.set	noreorder

#include <cp0.h>

#define UNPACK          0xa1000c00	/* unpack, uncached: its code and the packets with romboot */
#define UNPACK_SIZE     0xa000		/* rounded up: it ends before */
#define UNPACK_ENTRY    0x81000c00
#define STACK_TOP       0xa0100000

#define INTC            0xb000f000	/* INTC_STAT, then INTC_MASK at 0x10 */
#define DMAC            0xb000e000	/* D_CTRL, then D_STAT at 0x10 */
#define D_STAT_COMMON_M 0xffffe000	/* all of D_STAT but the status of the channels */

	.text

	.globl	_start
	.ent	_start
_start:
	nop
	nop
	nop				/* stage 1 writes a branch to the nop before decrypt here */
	nop
start_params:				/* and its five arguments in these immediates; the last six stay 0 */
	lui	$4, 0
	ori	$4, $4, 0
	lui	$5, 0
	ori	$5, $5, 0
	lui	$6, 0
	ori	$6, $6, 0
	lui	$7, 0
	ori	$7, $7, 0
	lui	$8, 0
	ori	$8, $8, 0
	lui	$9, 0
	ori	$9, $9, 0
	lui	$10, 0
	ori	$10, $10, 0
	lui	$11, 0
	ori	$11, $11, 0
	lui	$29, STACK_TOP >> 16
	j	UNPACK_ENTRY
	nop

decrypt:
	lui	$8, INTC >> 16		/* no interrupts enabled or pending */
	ori	$8, $8, INTC & 0xffff
	lw	$9, 0x10($8)		/* a bit written 1 toggles in the mask */
	sync
	sw	$9, 0x10($8)
	sync
	lw	$9, 0($8)		/* and clears in the status */
	sync
	sw	$9, 0($8)
	sync
	lui	$8, DMAC >> 16
	ori	$8, $8, DMAC & 0xffff
	lw	$9, 0x10($8)
	sync
	lui	$10, D_STAT_COMMON_M >> 16
	ori	$10, $10, D_STAT_COMMON_M & 0xffff
	and	$9, $9, $10
	sw	$9, 0x10($8)
	sync

	li	$8, CONFIG_K0_UNCACHED	/* the other bits at 0 turn the caches off */
	mtc0	$8, C0_CONFIG
	sync.p

	move	$8, $0			/* write the data cache back and invalidate it */
	li	$9, DCACHE_WAY_SIZE
1:
	sync
	cache	CACHE_DXWBIN, 0($8)
	sync
	cache	CACHE_DXWBIN, 1($8)
	sync
	addiu	$8, $8, CACHE_LINE_SIZE
	bne	$8, $9, 1b
	nop

	lui	$8, %hi(des_round_keys)	/* two round keys in each of $16 to $23 */
	addiu	$8, $8, %lo(des_round_keys)
	lq	$16, 0x00($8)
	lq	$17, 0x10($8)
	lq	$18, 0x20($8)
	lq	$19, 0x30($8)
	lq	$20, 0x40($8)
	lq	$21, 0x50($8)
	lq	$22, 0x60($8)
	lq	$23, 0x70($8)
	mtsab	$0, 8			/* the shift of qfsrv in des_block: 8 bytes, a round key */

	lui	$8, UNPACK >> 16
	addiu	$8, $8, UNPACK & 0xffff
	li	$9, UNPACK_SIZE
2:
	ld	$4, 0($8)
	jal	des_block
	addiu	$9, $9, -8
	sd	$2, 0($8)
	bnez	$9, 2b
	addiu	$8, $8, 8
	b	start_params
	nop
	.end	_start

/*
 * u_long des_block(u_long block): the 16 rounds of DES with the round keys in $16 to $23. There is no stack: the
 * return address is kept in $29, and $8 and $9, the pointer and the count of the caller, in $30 and $28.
 */
	.align	4
	.globl	des_block
	.ent	des_block
des_block:
	move	$29, $31
	move	$30, $8
	jal	des_ip
	move	$28, $9
	dsrl32	$26, $2, 0		/* $26: L, $27: R, each in the high word */
	dsll32	$27, $2, 0
	dsll32	$26, $26, 0
	li	$1, 16
1:
	jal	des_expand
	move	$4, $27
	xor	$2, $2, $16
	jal	des_sbox
	dsrl	$4, $2, 16		/* the 48 bits to the bottom */
	jal	des_perm
	move	$4, $2
	xor	$2, $26, $2
	move	$26, $27
	move	$27, $2
	move	$2, $16			/* rotate the 16 round keys by one */
	qfsrv	$16, $17, $16
	qfsrv	$17, $18, $17
	qfsrv	$18, $19, $18
	qfsrv	$19, $20, $19
	qfsrv	$20, $21, $20
	qfsrv	$21, $22, $21
	qfsrv	$22, $23, $22
	qfsrv	$23, $2, $23
	addiu	$1, $1, -1
	bnez	$1, 1b
	dsrl32	$2, $26, 0
	jal	des_fp
	or	$4, $27, $2		/* the halves swapped */
	move	$9, $28
	move	$8, $30
	jr	$29
	nop
	.end	des_block
