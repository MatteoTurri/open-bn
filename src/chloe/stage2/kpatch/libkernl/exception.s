/*
 * libkernl 2430: the entries of the exceptions given to SetTLBHandler and
 * SetDebugHandler.
 *
 * Both keep the registers in save_area and return from the exception to
 * their second half, which calls the handler of the program on a stack of its
 * own. The handler of a TLB exception returns to the program through the
 * system call of _TLBReturn; that of a debug exception does not return.
 */

#include <cp0.h>

#define STACK_SIZE	4096

	.set	noreorder

/* Keeps the registers but $26 and $27, which belong to the kernel. */
	.macro	SAVE_REGISTERS
	la	$26, save_area
	.set	noat
	sq	$1, 16($26)
	.set	at
	sq	$2, 32($26)
	sq	$3, 48($26)
	sq	$4, 64($26)
	sq	$5, 80($26)
	sq	$6, 96($26)
	sq	$7, 112($26)
	sq	$8, 128($26)
	sq	$9, 144($26)
	sq	$10, 160($26)
	sq	$11, 176($26)
	sq	$12, 192($26)
	sq	$13, 208($26)
	sq	$14, 224($26)
	sq	$15, 240($26)
	sq	$16, 256($26)
	sq	$17, 272($26)
	sq	$18, 288($26)
	sq	$19, 304($26)
	sq	$20, 320($26)
	sq	$21, 336($26)
	sq	$22, 352($26)
	sq	$23, 368($26)
	sq	$24, 384($26)
	sq	$25, 400($26)
	sq	$28, 448($26)
	sq	$29, 464($26)
	sq	$30, 480($26)
	sq	$31, 496($26)
	mfhi	$2
	sd	$2, save_hi
	mfhi1	$2
	sd	$2, save_hi1
	mflo	$2
	sd	$2, save_lo
	mflo1	$2
	sd	$2, save_lo1
	mfsa	$2
	sd	$2, save_sa
	.endm

	.text
	.align	7

/* handler(status, cause, epc, badvaddr, registers) */
	.globl	_TLBException
	.ent	_TLBException
_TLBException:
	SAVE_REGISTERS
	mfc0	$4, C0_STATUS		/* the arguments of the handler */
	mfc0	$5, C0_CAUSE
	mfc0	$6, C0_EPC
	mfc0	$7, C0_BADVADDR
	la	$8, save_area
	sw	$6, save_epc
	.set	noat
	la	$1, call_tlb_handler
	mtc0	$1, C0_EPC
	sync.p
	mfc0	$1, C0_STATUS		/* interrupts off */
	li	$2, ~STATUS_IE
	and	$1, $1, $2
	mtc0	$1, C0_STATUS
	sync.p
	eret
	.set	at

call_tlb_handler:
	.set	noat
	lui	$1, %hi(_tlb_handler)
	lw	$1, %lo(_tlb_handler)($1)
	lui	$29, %hi(save_area)	/* the stack ends where the registers begin */
	jalr	$1
	addiu	$29, $29, %lo(save_area)
	li	$3, -84			/* the system call of _TLBReturn, TLB_RETURN */
	syscall
	nop
	.set	at
	.end	_TLBException

/* Returns to the program with the registers kept by _TLBException. */
	.align	6
	.globl	_TLBReturn
	.ent	_TLBReturn
_TLBReturn:
	.set	noat
	mfc0	$1, C0_STATUS
	li	$26, ~(STATUS_IE | STATUS_EXL | STATUS_KSU_M)
	and	$1, $1, $26
	mtc0	$1, C0_STATUS
	sync.p
	lw	$2, save_epc
	mtc0	$2, C0_EPC
	sync.p
	ld	$2, save_hi
	mthi	$2
	ld	$2, save_hi1
	mthi1	$2
	ld	$2, save_lo
	mtlo	$2
	ld	$2, save_lo1
	mtlo1	$2
	ld	$2, save_sa
	mtsa	$2
	sync.p
	la	$26, save_area
	lq	$1, 16($26)
	lq	$2, 32($26)
	lq	$3, 48($26)
	lq	$4, 64($26)
	lq	$5, 80($26)
	lq	$6, 96($26)
	lq	$7, 112($26)
	lq	$8, 128($26)
	lq	$9, 144($26)
	lq	$10, 160($26)
	lq	$11, 176($26)
	lq	$12, 192($26)
	lq	$13, 208($26)
	lq	$14, 224($26)
	lq	$15, 240($26)
	lq	$16, 256($26)
	lq	$17, 272($26)
	lq	$18, 288($26)
	lq	$19, 304($26)
	lq	$20, 320($26)
	lq	$21, 336($26)
	lq	$22, 352($26)
	lq	$23, 368($26)
	lq	$24, 384($26)
	lq	$25, 400($26)
	lq	$28, 448($26)
	lq	$29, 464($26)
	lq	$30, 480($26)
	lq	$31, 496($26)
	mfc0	$26, C0_STATUS
	ori	$26, $26, STATUS_IE | STATUS_EXL | STATUS_KSU_USER
	mtc0	$26, C0_STATUS
	sync.p
	eret
	.set	at
	.end	_TLBReturn

/* handler(status, cause, epc, badvaddr, badpaddr, registers) */
	.align	6
	.globl	_DebugException
	.ent	_DebugException
_DebugException:
	SAVE_REGISTERS
	mfc0	$4, C0_STATUS		/* the arguments of the handler */
	mfc0	$5, C0_CAUSE
	mfc0	$6, C0_EPC
	mfc0	$7, C0_BADVADDR
	mfc0	$8, C0_BADPADDR
	la	$9, save_area
	.set	noat
	la	$1, call_debug_handler
	mtc0	$1, C0_EPC
	sync.p
	mfc0	$1, C0_STATUS		/* interrupts off */
	li	$2, ~STATUS_IE
	and	$1, $1, $2
	mtc0	$1, C0_STATUS
	sync.p
	eret
	.set	at

call_debug_handler:
	andi	$2, $5, 0x7c		/* the code of the exception, times 4 */
	.set	noat
	lui	$1, %hi(_debug_handlers)
	addu	$1, $1, $2
	lw	$1, %lo(_debug_handlers)($1)
	lui	$29, %hi(save_area)
	jalr	$1
	addiu	$29, $29, %lo(save_area)
	break	0x3ff, 0x3ff		/* the handler is not meant to return */
	.set	at
	.end	_DebugException

	.bss
	.align	6
	.space	STACK_SIZE
save_area:
	.space	32 * 16			/* $0-$31 */
save_hi:
	.space	8
save_hi1:
	.space	8
save_lo:
	.space	8
save_lo1:
	.space	8
save_sa:
	.space	8
save_epc:
	.space	8
